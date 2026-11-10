# T4: referência de cor da VFX_AoE sem cenário (sem chão, montanhas, névoa, DOF e céu), fundo 24,24,32, um prefab na origem.
# Uso: copie RunRef.gd e RunRef.tscn para a raiz de sprites/demo; depois
#   Godot_v4.7.2-stable_win64.exe --path sprites/demo --resolution 640x360 --fixed-fps 60 --quit-after 100 \
#     --write-movie <pasta>/f.png res://RunRef.tscn -- AoE01
# As partículas começam no _ready: o quadro N do filme corresponde ao quadro N do nosso runtime.
# Segundo argumento opcional (faíscas): nome do filho do prefab a manter; os outros filhos são liberados.
# ALL mantém todos os filhos (prefab inteiro com seed): ... res://RunRef.tscn -- AoE01 ALL 100007
#   ... res://RunRef.tscn -- AoE01 AnticipationParticles
# Terceiro argumento opcional: seed das GPUParticles3D (use_fixed_seed); sem ele a seed é 1.
#   ... res://RunRef.tscn -- AoE01 AnticipationParticles 7
extends Node

func _ready():
	var args = OS.get_cmdline_user_args()
	var alvo = args[0]
	var cena = load("res://Scenes/VFX_AoE.tscn").instantiate()
	for nome in ["Scene/Mountains", "Scene/Ground", "AoE01", "AoE02"]:
		if nome != alvo:
			cena.get_node(nome).free()
	var prefab = cena.get_node(alvo)
	prefab.transform = Transform3D.IDENTITY
	if args.size() > 1 and args[1] != "ALL":
		for child in prefab.get_children():
			if child.name != args[1]:
				child.free()
	var we = cena.get_node("Scene/WorldEnvironment")
	var env = we.environment.duplicate()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color8(24, 24, 32)
	env.background_energy_multiplier = 1.0
	env.volumetric_fog_enabled = false
	we.environment = env
	var ca = we.camera_attributes.duplicate()
	ca.dof_blur_far_enabled = false
	we.camera_attributes = ca
	var semente = int(args[2]) if args.size() > 2 else 1
	for child in prefab.get_children():
		if child is GPUParticles3D:
			child.use_fixed_seed = true
			child.seed = semente
	add_child(cena)
	prefab.play_particles = true
