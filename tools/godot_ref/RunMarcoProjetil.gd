extends Node3D

var prefab: PackedScene
var camera: Camera3D
var quadro := 0
var automatico := false
var pasta_captura := ""
var instancias_ativas: Array[Dictionary] = []

func _ready() -> void:
	var args := OS.get_cmdline_user_args()
	if args.is_empty():
		push_error("Informe o caminho res:// da cena de projétil após --")
		get_tree().quit(1)
		return
	prefab = load(args[0]) as PackedScene
	if prefab == null:
		push_error("Falha ao carregar cena: " + args[0])
		get_tree().quit(1)
		return
	camera = $Camera3D
	automatico = args.has("--automatico")
	for a in args:
		if a.begins_with("--capturar="):
			pasta_captura = a.substr(11)
	set_physics_process(true)

func disparar() -> void:
	var instancia := prefab.instantiate()
	add_child(instancia)
	if get_viewport().get_camera_3d() != camera or instancia.find_child("WorldEnvironment", true, false) or instancia.find_child("Camera3D", true, false):
		push_error("O projétil interferiu na câmera ou ambiente da cena hospedeira")
		get_tree().quit(1)
		return
	var impacto := instancia.get_node_or_null("Impacto")
	if impacto == null or impacto.get_parent() != instancia or absf(impacto.position.x - 4.8) > 0.001:
		push_error("Impacto inválido ou fora de x=4.8 relativo à raiz")
		get_tree().quit(1)
		return
	instancias_ativas.append({ "no": instancia, "inicio": quadro })

func _unhandled_input(event: InputEvent) -> void:
	if prefab and event.is_action_pressed("ui_accept"):
		disparar()

func _capturar(nome: String) -> void:
	if pasta_captura.is_empty():
		return
	await RenderingServer.frame_post_draw
	var img := get_viewport().get_texture().get_image()
	img.save_png(pasta_captura.path_join(nome + ".png"))

func _physics_process(_delta: float) -> void:
	quadro += 1
	var restantes: Array[Dictionary] = []
	for item in instancias_ativas:
		var no: Node3D = item["no"]
		if quadro - int(item["inicio"]) >= 96:
			no.queue_free()
		else:
			restantes.append(item)
	instancias_ativas = restantes
	if automatico and prefab and quadro in [4, 112]:
		disparar()
	if automatico and not pasta_captura.is_empty():
		if quadro == 8:
			_capturar("d1_f04_clarao")
		elif quadro == 28:
			_capturar("d1_f24_voo")
		elif quadro == 64:
			_capturar("d1_f60_impacto")
		elif quadro == 106:
			_capturar("entre_disparos_vazio")
		elif quadro == 116:
			_capturar("d2_f04_clarao")
		elif quadro == 136:
			_capturar("d2_f24_voo")
		elif quadro == 172:
			_capturar("d2_f60_impacto")
		elif quadro >= 212:
			get_tree().quit(0)
