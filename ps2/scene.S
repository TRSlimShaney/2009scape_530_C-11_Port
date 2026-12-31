# The saved scene, as a part of the program
	.section .data
	.balign 64
	.globl sceneFile
sceneFile:
	.incbin "scene.rt4s"
	.balign 64
