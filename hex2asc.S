# hexmain.S

  # Written 2015-09-04 by F Lundevall

  # Copyright abandonded - this file is in the public domain.



.text

.globl hex2asc



hex2asc:

li a0, 17 # test number (from 0 to 15)


addi    sp,sp,-4

sw      ra,0(sp)


jal hexasc # call hexasc


li a7, 11 # write a0 to stdout

ecall



lw      ra,0(sp)

addi    sp,sp,4

jr      ra



  # You can write your own code for hexasc here

  #

  # hexasc: konvertera värde 0..15 i a0 till ASCII-tecken

  # retur: a0 = ASCII ('0'..'9', 'A'..'F')



  hexasc:

      andi a0, a0, 0xF      # säkra att värdet bara är 0..15

      slti t0, a0, 10       # sätt t0=1 om a0 < 10

      bnez t0, .digit       # hoppa om talet är 0–9

      addi a0, a0, 55       # annars: A=65 = 10+55 ? 'A'..'F'

      jr   ra



  .digit:

      addi a0, a0, 48       # 0 ? '0'(48), 9 ? '9'(57)

      jr   ra