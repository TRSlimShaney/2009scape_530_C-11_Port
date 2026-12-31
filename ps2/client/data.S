// The pack is where the heap only comes when it has been copied into it (build.sh gives the address).
    .section .rodata
    .global recordingFile, recordingEnd, packFile
    .balign 64
recordingFile: .incbin "recording"
recordingEnd:
    .section .pack, "a", @progbits
    .balign 64
packFile: .incbin "pack"
