# Uso: copie Run.gd e Run.tscn para a raiz de sprites/demo; Godot_v4.7.2-stable_win64.exe --path sprites/demo res://Run.tscn -- AoE
extends Node

func _ready():
	var args = OS.get_cmdline_user_args()
	var inst = load("res://Scenes/VFX_%s.tscn" % args[0]).instantiate()
	add_child(inst)
	await get_tree().process_frame
	_play(inst)

func _play(n):
	if "play_particles" in n:
		n.play_particles = true
	for c in n.get_children():
		_play(c)
