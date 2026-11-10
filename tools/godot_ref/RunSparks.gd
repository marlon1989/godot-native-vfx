# S3: uma camada da cena original, sem geometria visível do cenário.
# Preserva transformações, câmera, glow e a colisão invisível do chão (topo -0.9).
# -- VFX_Sparks01|VFX_Sparks02 seed; filme 640x360, --fixed-fps 60.
extends Node

func _ready():
	var args = OS.get_cmdline_user_args()
	assert(args.size() == 2 and args[0] in ["VFX_Sparks01", "VFX_Sparks02"])
	var cena = load("res://Scenes/VFX_Sparks.tscn").instantiate()
	for nome in ["Scene/Mountains", "Scene/Cube", "Scene/Ground/MeshInstance3D"]:
		cena.get_node(nome).free()
	for nome in ["VFX_Sparks01", "VFX_Sparks02"]:
		if nome != args[0]:
			cena.get_node(nome).free()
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
	var particles = cena.get_node(args[0] + "/Sparks")
	particles.use_fixed_seed = true
	particles.seed = int(args[1])
	add_child(cena)
