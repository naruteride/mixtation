// 키패드 순서대로 {PCM 주소, 샘플 수}를 저장한다.
.section .rodata.pads, "a"
.balign 4
.global pads
pads:
.macro pad name
  .long 1f
  .long (2f - 1f) / 2
  .pushsection .rodata.pcm, "a"
  .balign 4
1:
  .incbin "../../samples/\name\().wav", 44
2:
  .popsection
.endm

pad KICK
pad SNARE
pad HAT
pad BASS
pad HORN
pad SIREN
pad LASER
pad STAB
pad RISE
pad DROP
pad REV
pad BELL
