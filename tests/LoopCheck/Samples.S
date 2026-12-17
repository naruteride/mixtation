// samples 폴더의 22,050 Hz 모노 16비트 WAV에서 44바이트 헤더만 건너뛴다.
.section .rodata.samples, "a"
.macro sample name
  .balign 4
  .global \name
\name:
  .long 1f
  .long (2f - 1f) / 2
1:
  .incbin "../../samples/\name\().wav", 44
2:
.endm

sample KICK
sample SNARE
sample HAT
sample BASS
sample STAB
sample LASER
sample BELL
