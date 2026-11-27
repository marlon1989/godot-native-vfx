extends Node3D

var prefab: PackedScene
var camera: Camera3D
var quadro := 0

func _ready() -> void:
	var args := OS.get_cmdline_user_args()
	if args.is_empty():
		push_error("Informe o caminho res:// da cena de impacto após --")
		get_tree().quit(1)
		return
	prefab = load(args[0]) as PackedScene
	if prefab == null:
		get_tree().quit(1)
		return
	camera = $Camera3D
	set_physics_process(args.has("--automatico"))

func disparar() -> void:
	var instancia := prefab.instantiate()
	add_child(instancia)
	if get_viewport().get_camera_3d() != camera or instancia.find_child("WorldEnvironment", true, false):
		push_error("O impacto interferiu na cena hospedeira")
		get_tree().quit(1)
		return
	get_tree().create_timer(1.0).timeout.connect(instancia.queue_free)

func _unhandled_input(event: InputEvent) -> void:
	if prefab and event.is_action_pressed("ui_accept"):
		disparar()

func _physics_process(_delta: float) -> void:
	quadro += 1
	if prefab and quadro in [4, 70]:
		disparar()
