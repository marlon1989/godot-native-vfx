# S4: um prefab Impact/Muzzle de VFX_Projectile, sem geometria visivel.
# -- <prefab> <filho|ALL> <seed>; a forma legada -- <prefab> <seed> usa ALL.
# Filme tardio 640x360, --fixed-fps 60, --quit-after 32; captura q0..q31.
extends Node

const PREFABS = ["vfx_Projectile01_Impact", "vfx_Projectile01_Muzzle",
                 "vfx_Projectile02_Impact", "vfx_Projectile02_Muzzle"]

func _isolate_scene(cena, selected):
	cena.set_script(null)
	for nome in ["Scene/Mountains", "Scene/Ground", "Scene/Wall", "Scene/CSGSphere3D",
	             "Scene/WorldEnvironment/Camera3D"]:
		cena.get_node(nome).free()
	for nome in ["vfx_Projectile01", "vfx_Projectile02"] + PREFABS:
		if nome != selected:
			cena.get_node("Scene/" + nome).free()

func _select_child(prefab, selected):
	if selected == "ALL":
		return
	var target = prefab.get_node_or_null(selected)
	assert(target is GPUParticles3D)
	for child in prefab.get_children():
		if child != target:
			child.free()

func _prepare_prefab(prefab, selected, seed):
	prefab.visible = true
	prefab.transform = Transform3D.IDENTITY
	_select_child(prefab, selected)
	for ps in prefab.get_children():
		if ps is GPUParticles3D:
			ps.use_fixed_seed = true
			ps.seed = seed

func _prepare_background(cena):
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

func _ready():
	var args = OS.get_cmdline_user_args()
	assert(args.size() in [2, 3] and args[0] in PREFABS)
	var selected = args[1] if args.size() == 3 else "ALL"
	var seed_index = 2 if args.size() == 3 else 1
	var cena = load("res://Scenes/VFX_Projectile.tscn").instantiate()
	_isolate_scene(cena, args[0])
	var prefab = cena.get_node("Scene/" + args[0])
	_prepare_prefab(prefab, selected, int(args[seed_index]))
	_prepare_background(cena)
	add_child(cena)
	prefab.play_particles = true
