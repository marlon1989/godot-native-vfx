# Exporte os mipmaps do importador do Godot já descomprimidos, em um atlas PNG textual.
# Godot --headless --path <demo-importado> --script <arquivo.gd> -- res://Textures/X.png <X.png.mips>
extends SceneTree

const MAX_SIDE = 512

func _initialize():
	var args = OS.get_cmdline_user_args()
	if args.size() != 2:
		push_error("Uso: exportar_mips.gd -- res://Textures/X.png <X.png.mips>")
		quit(1)
		return
	quit(0 if exportar(args[0], args[1]) else 1)

func exportar(source: String, destination: String) -> bool:
	var texture = load(source) as Texture2D
	if texture == null:
		return false
	var image = texture.get_image()
	if image.is_compressed() and image.decompress() != OK:
		return false
	image.convert(Image.FORMAT_RGBA8)
	var size = image.get_size()
	var level = 0
	while maxi(size.x, size.y) > MAX_SIDE:
		size = Vector2i(maxi(size.x / 2, 1), maxi(size.y / 2, 1))
		level += 1
	if level > image.get_mipmap_count():
		push_error("A textura importada precisa de mipmaps")
		return false
	var data = image.get_data().slice(image.get_mipmap_offset(level))
	var rows = ceili(float(data.size()) / (size.x * 4))
	data.resize(rows * size.x * 4)
	var atlas = Image.create_from_data(size.x, rows, false, Image.FORMAT_RGBA8, data)
	var file = FileAccess.open(destination, FileAccess.WRITE)
	if file == null:
		return false
	file.store_line("%d %d" % [size.x, size.y])
	file.store_line(Marshalls.raw_to_base64(atlas.save_png_to_buffer()))
	return file.get_error() == OK
