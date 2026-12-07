// Run-time library, written in MIPS assembly for MARS.
//
// Only the routines a program uses are copied into its .asm file (together
// with the routines they need themselves).
//
// Two kinds of routines:
//  * library functions called from the program (rt_printf, rt_malloc, ...)
//    use the program's calling convention: arguments on the stack at
//    0($sp), 4($sp), ... (8-byte aligned for double / long long), result in
//    $v0 or $f0. They may change any register except $sp, $fp and $ra
//    (the program keeps all its values in memory).
//  * helpers used by the generated code itself (64-bit arithmetic and
//    conversions): arguments in $a0-$a3 / $f12, results in $v0/$v1 / $f12.
//    They keep every register except $a0-$a3, $v0, $v1, $f12-$f19 and $ra,
//    because the generated code still has values in $t0-$t5 / $f0-$f5.
//
// MARS system calls used: 4 print string, 8 read string, 9 sbrk,
// 11 print char, 17 exit with a code.
#include "mips.hpp"

namespace mips {

namespace {

struct Routine {
    const char* name;
    vector<string> needs;
    const char* code;
};

// ---------------------------------------------------------------------------
// 64-bit integer helpers (long long). A value x is the register pair
// (high, low); the arguments are x = ($a1, $a0) and y = ($a3, $a2).
// ---------------------------------------------------------------------------
const Routine R_LLMUL = {"rt_llmul", {}, R"ASM(
# ($v1,$v0) = ($a1,$a0) * ($a3,$a2), low 64 bits of the product
rt_llmul:
	multu $a0, $a2
	mflo $v0
	mfhi $v1
	mul  $a3, $a0, $a3
	addu $v1, $v1, $a3
	mul  $a1, $a1, $a2
	addu $v1, $v1, $a1
	jr   $ra
)ASM"};

const Routine R_UDIVMOD = {"rt_udivmod64", {}, R"ASM(
# unsigned 64-bit division by shift and subtract (64 steps)
#   in : n = ($a1,$a0), d = ($a3,$a2)
#   out: quotient ($v1,$v0), remainder ($a1,$a0)
rt_udivmod64:
	addiu $sp, $sp, -20
	sw   $s0, 0($sp)
	sw   $s1, 4($sp)
	sw   $s2, 8($sp)
	sw   $s3, 12($sp)
	sw   $s4, 16($sp)
	move $v0, $zero                 # quotient
	move $v1, $zero
	move $s0, $zero                 # remainder ($s1,$s0)
	move $s1, $zero
	li   $s2, 64
rt_udm_loop:
	srl  $s4, $s1, 31               # bit that leaves the remainder
	sll  $s1, $s1, 1                # remainder = remainder << 1 | top bit of n
	srl  $s3, $s0, 31
	or   $s1, $s1, $s3
	sll  $s0, $s0, 1
	srl  $s3, $a1, 31
	or   $s0, $s0, $s3
	sll  $a1, $a1, 1                # n <<= 1
	srl  $s3, $a0, 31
	or   $a1, $a1, $s3
	sll  $a0, $a0, 1
	sll  $v1, $v1, 1                # quotient <<= 1
	srl  $s3, $v0, 31
	or   $v1, $v1, $s3
	sll  $v0, $v0, 1
	bnez $s4, rt_udm_sub            # remainder >= 2^64 > d
	bltu $s1, $a3, rt_udm_next      # remainder < d ?
	bne  $s1, $a3, rt_udm_sub
	bltu $s0, $a2, rt_udm_next
rt_udm_sub:
	sltu $s3, $s0, $a2              # remainder -= d
	subu $s0, $s0, $a2
	subu $s1, $s1, $a3
	subu $s1, $s1, $s3
	ori  $v0, $v0, 1
rt_udm_next:
	addiu $s2, $s2, -1
	bnez $s2, rt_udm_loop
	move $a0, $s0
	move $a1, $s1
	lw   $s0, 0($sp)
	lw   $s1, 4($sp)
	lw   $s2, 8($sp)
	lw   $s3, 12($sp)
	lw   $s4, 16($sp)
	addiu $sp, $sp, 20
	jr   $ra
)ASM"};

const Routine R_ULLDIV = {"rt_ulldiv", {"rt_udivmod64"}, R"ASM(
rt_ulldiv:                          # unsigned 64-bit x / y
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	jal  rt_udivmod64
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_ULLMOD = {"rt_ullmod", {"rt_udivmod64"}, R"ASM(
rt_ullmod:                          # unsigned 64-bit x % y
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	jal  rt_udivmod64
	move $v0, $a0
	move $v1, $a1
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_LLDIVMOD = {"rt_lldivmod", {"rt_udivmod64"}, R"ASM(
# signed 64-bit division: divides |x| by |y|, then fixes the signs
# (C rules: the quotient goes towards 0, the remainder has the sign of x)
#   out: quotient ($v1,$v0), remainder ($a1,$a0)
rt_lldivmod:
	addiu $sp, $sp, -16
	sw   $ra, 0($sp)
	sw   $s5, 4($sp)
	sw   $s6, 8($sp)
	xor  $s5, $a1, $a3              # sign of the quotient (bit 31)
	move $s6, $a1                   # sign of the remainder
	bgez $a1, rt_lldm_x
	sltu $v0, $zero, $a0            # x = -x
	subu $a0, $zero, $a0
	subu $a1, $zero, $a1
	subu $a1, $a1, $v0
rt_lldm_x:
	bgez $a3, rt_lldm_y
	sltu $v0, $zero, $a2            # y = -y
	subu $a2, $zero, $a2
	subu $a3, $zero, $a3
	subu $a3, $a3, $v0
rt_lldm_y:
	jal  rt_udivmod64
	bgez $s5, rt_lldm_q
	sltu $a2, $zero, $v0            # quotient = -quotient
	subu $v0, $zero, $v0
	subu $v1, $zero, $v1
	subu $v1, $v1, $a2
rt_lldm_q:
	bgez $s6, rt_lldm_r
	sltu $a2, $zero, $a0            # remainder = -remainder
	subu $a0, $zero, $a0
	subu $a1, $zero, $a1
	subu $a1, $a1, $a2
rt_lldm_r:
	lw   $ra, 0($sp)
	lw   $s5, 4($sp)
	lw   $s6, 8($sp)
	addiu $sp, $sp, 16
	jr   $ra
)ASM"};

const Routine R_LLDIV = {"rt_lldiv", {"rt_lldivmod"}, R"ASM(
rt_lldiv:                           # signed 64-bit x / y
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	jal  rt_lldivmod
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_LLMOD = {"rt_llmod", {"rt_lldivmod"}, R"ASM(
rt_llmod:                           # signed 64-bit x % y
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	jal  rt_lldivmod
	move $v0, $a0
	move $v1, $a1
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_LLSHL = {"rt_llshl", {}, R"ASM(
rt_llshl:                           # ($v1,$v0) = ($a1,$a0) << $a2
	andi $a2, $a2, 63
	slti $a3, $a2, 32
	bnez $a3, rt_shl_small
	addiu $a2, $a2, -32
	sllv $v1, $a0, $a2              # count >= 32: low word moves to the high word
	move $v0, $zero
	jr   $ra
rt_shl_small:
	move $v0, $a0
	move $v1, $a1
	beqz $a2, rt_shl_done
	sllv $v1, $a1, $a2
	li   $a3, 32
	subu $a3, $a3, $a2
	srlv $a3, $a0, $a3              # bits carried into the high word
	or   $v1, $v1, $a3
	sllv $v0, $a0, $a2
rt_shl_done:
	jr   $ra
)ASM"};

const Routine R_LLSHR = {"rt_llshr", {}, R"ASM(
rt_llshr:                           # ($v1,$v0) = ($a1,$a0) >> $a2   (signed: copies the sign bit)
	andi $a2, $a2, 63
	slti $a3, $a2, 32
	bnez $a3, rt_sar_small
	addiu $a2, $a2, -32
	srav $v0, $a1, $a2
	sra  $v1, $a1, 31
	jr   $ra
rt_sar_small:
	move $v0, $a0
	move $v1, $a1
	beqz $a2, rt_sar_done
	srlv $v0, $a0, $a2
	li   $a3, 32
	subu $a3, $a3, $a2
	sllv $a3, $a1, $a3
	or   $v0, $v0, $a3
	srav $v1, $a1, $a2
rt_sar_done:
	jr   $ra
)ASM"};

const Routine R_ULLSHR = {"rt_ullshr", {}, R"ASM(
rt_ullshr:                          # ($v1,$v0) = ($a1,$a0) >> $a2   (unsigned: fills with 0)
	andi $a2, $a2, 63
	slti $a3, $a2, 32
	bnez $a3, rt_shr_small
	addiu $a2, $a2, -32
	srlv $v0, $a1, $a2
	move $v1, $zero
	jr   $ra
rt_shr_small:
	move $v0, $a0
	move $v1, $a1
	beqz $a2, rt_shr_done
	srlv $v0, $a0, $a2
	li   $a3, 32
	subu $a3, $a3, $a2
	sllv $a3, $a1, $a3
	or   $v0, $v0, $a3
	srlv $v1, $a1, $a2
rt_shr_done:
	jr   $ra
)ASM"};

const Routine R_LLCMP = {"rt_llcmp", {}, R"ASM(
rt_llcmp:                           # $v0 = -1, 0, 1 as x <, ==, > y (signed)
	blt  $a1, $a3, rt_llcmp_lt
	bgt  $a1, $a3, rt_llcmp_gt
	bltu $a0, $a2, rt_llcmp_lt
	bgtu $a0, $a2, rt_llcmp_gt
	li   $v0, 0
	jr   $ra
rt_llcmp_lt:
	li   $v0, -1
	jr   $ra
rt_llcmp_gt:
	li   $v0, 1
	jr   $ra
)ASM"};

const Routine R_ULLCMP = {"rt_ullcmp", {}, R"ASM(
rt_ullcmp:                          # $v0 = -1, 0, 1 as x <, ==, > y (unsigned)
	bltu $a1, $a3, rt_ullcmp_lt
	bgtu $a1, $a3, rt_ullcmp_gt
	bltu $a0, $a2, rt_ullcmp_lt
	bgtu $a0, $a2, rt_ullcmp_gt
	li   $v0, 0
	jr   $ra
rt_ullcmp_lt:
	li   $v0, -1
	jr   $ra
rt_ullcmp_gt:
	li   $v0, 1
	jr   $ra
)ASM"};

const Routine R_TWO32 = {"rt_two32", {}, R"ASM(
	.data
	.align 3
rt_two32:	.double 4294967296.0
rt_two31:	.double 2147483648.0
	.text
)ASM"};

const Routine R_LL2D = {"rt_ll2d", {"rt_two32"}, R"ASM(
rt_ll2d:                            # $f12 = (double) ($a1,$a0), signed
	mtc1 $a1, $f12
	cvt.d.w $f12, $f12              # high word (signed) ...
	la   $v0, rt_two32
	lwc1 $f14, 0($v0)
	lwc1 $f15, 4($v0)
	mul.d $f12, $f12, $f14          # ... * 2^32
	mtc1 $a0, $f16
	cvt.d.w $f16, $f16
	bgez $a0, rt_ll2d_pos
	add.d $f16, $f16, $f14          # low word is unsigned
rt_ll2d_pos:
	add.d $f12, $f12, $f16
	jr   $ra
)ASM"};

const Routine R_ULL2D = {"rt_ull2d", {"rt_two32"}, R"ASM(
rt_ull2d:                           # $f12 = (double) ($a1,$a0), unsigned
	la   $v0, rt_two32
	lwc1 $f14, 0($v0)
	lwc1 $f15, 4($v0)
	mtc1 $a1, $f12
	cvt.d.w $f12, $f12
	bgez $a1, rt_ull2d_hi
	add.d $f12, $f12, $f14
rt_ull2d_hi:
	mul.d $f12, $f12, $f14
	mtc1 $a0, $f16
	cvt.d.w $f16, $f16
	bgez $a0, rt_ull2d_lo
	add.d $f16, $f16, $f14
rt_ull2d_lo:
	add.d $f12, $f12, $f16
	jr   $ra
)ASM"};

const Routine R_D2ULL = {"rt_d2ull", {"rt_two32"}, R"ASM(
# ($v1,$v0) = (unsigned long long) $f12   (towards 0; $f12 >= 0)
rt_d2ull:
	la   $v0, rt_two32
	lwc1 $f14, 0($v0)
	lwc1 $f15, 4($v0)
	lwc1 $f18, 8($v0)               # 2^31
	lwc1 $f19, 12($v0)
	div.d $f16, $f12, $f14          # high word = trunc(x / 2^32)
	c.lt.d $f16, $f18
	bc1t rt_d2ull_h1
	sub.d $f16, $f16, $f18
	trunc.w.d $f16, $f16
	mfc1 $v1, $f16
	lui  $a0, 0x8000
	addu $v1, $v1, $a0
	j    rt_d2ull_h2
rt_d2ull_h1:
	trunc.w.d $f16, $f16
	mfc1 $v1, $f16
rt_d2ull_h2:
	mtc1 $v1, $f16                  # low word = x - high * 2^32
	cvt.d.w $f16, $f16
	bgez $v1, rt_d2ull_p
	add.d $f16, $f16, $f14
rt_d2ull_p:
	mul.d $f16, $f16, $f14
	sub.d $f16, $f12, $f16
	c.lt.d $f16, $f18
	bc1t rt_d2ull_l1
	sub.d $f16, $f16, $f18
	trunc.w.d $f16, $f16
	mfc1 $v0, $f16
	lui  $a0, 0x8000
	addu $v0, $v0, $a0
	jr   $ra
rt_d2ull_l1:
	trunc.w.d $f16, $f16
	mfc1 $v0, $f16
	jr   $ra
)ASM"};

const Routine R_D2LL = {"rt_d2ll", {"rt_d2ull"}, R"ASM(
rt_d2ll:                            # ($v1,$v0) = (long long) $f12   (towards 0)
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	mtc1 $zero, $f14
	cvt.d.w $f14, $f14
	c.lt.d $f12, $f14
	bc1f rt_d2ll_pos
	neg.d $f12, $f12
	jal  rt_d2ull
	sltu $a0, $zero, $v0            # negate the result
	subu $v0, $zero, $v0
	subu $v1, $zero, $v1
	subu $v1, $v1, $a0
	j    rt_d2ll_done
rt_d2ll_pos:
	jal  rt_d2ull
rt_d2ll_done:
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

// ---------------------------------------------------------------------------
// Output: every character goes through rt_putc, which writes to the console
// or into a string (sprintf).
// ---------------------------------------------------------------------------
const Routine R_PUTC = {"rt_putc", {}, R"ASM(
	.data
rt_out_mode:	.word 0             # 0 console, 2 string
rt_out_ptr:	.word 0
rt_out_count:	.word 0
	.text
# rt_putc: writes the character in $a0. Keeps every register except $v0, $v1.
rt_putc:
	addiu $sp, $sp, -16
	sw   $a0, 0($sp)
	sw   $a1, 4($sp)
	sw   $a2, 8($sp)
	lw   $v1, rt_out_count
	addiu $v1, $v1, 1
	sw   $v1, rt_out_count
	lw   $v1, rt_out_mode
	beqz $v1, rt_putc_console
	lw   $v1, rt_out_ptr            # into a string (sprintf)
	sb   $a0, 0($v1)
	addiu $v1, $v1, 1
	sw   $v1, rt_out_ptr
	j    rt_putc_done
rt_putc_console:
	li   $v0, 11
	syscall
rt_putc_done:
	lw   $a0, 0($sp)
	lw   $a1, 4($sp)
	lw   $a2, 8($sp)
	addiu $sp, $sp, 16
	jr   $ra
)ASM"};

// ---------------------------------------------------------------------------
// rt_format: the printf engine.
//   in : $a0 = format string, $a1 = address of the first argument after it
//   out: $v0 = number of characters written
// Supports %d %i %u %x %X %o %c %s %p %f %F %e %E %g %G %% with the flags
// - 0 + space #, a width and a precision (also *), and the lengths h hh l ll.
// Long, because it is one loop over the format string with a case for each
// conversion; the field is padded by the shared code at rt_fmt_field.
// ---------------------------------------------------------------------------
const Routine R_FORMAT = {"rt_format", {"rt_putc", "rt_udivmod64", "rt_d2ull", "rt_two32"}, R"ASM(
	.data
rt_numbuf:	.space 400              # %f: the fraction digits, first
	.space 400                      # digits of a number, built backwards before rt_nb_end
rt_nb_end:	.space 404              # %f: '.' and the fraction are copied here
rt_f_sign:	.word 0                 # sign character of the field, 0 = none
rt_f_prefix:	.word 0                 # "0x" / "0" prefix (address), 0 = none
rt_f_zeros:	.word 0                 # zeros required by the precision
rt_hex_lower:	.asciiz "0123456789abcdef"
rt_hex_upper:	.asciiz "0123456789ABCDEF"
rt_pfx_x:	.asciiz "0x"
rt_pfx_X:	.asciiz "0X"
rt_pfx_o:	.asciiz "0"
rt_null_str:	.asciiz "(null)"
rt_inf_str:	.asciiz "inf"
rt_nan_str:	.asciiz "nan"
	.align 3
rt_half:	.double 0.5
rt_ten:	.double 10.0
	.text
rt_format:
	addiu $sp, $sp, -40
	sw   $ra, 0($sp)
	sw   $s0, 4($sp)
	sw   $s1, 8($sp)
	sw   $s2, 12($sp)
	sw   $s3, 16($sp)
	sw   $s4, 20($sp)
	sw   $s5, 24($sp)
	sw   $s6, 28($sp)
	sw   $s7, 32($sp)
	move $s0, $a0                   # format pointer
	move $s1, $a1                   # argument pointer
	sw   $zero, rt_out_count
rt_fmt_loop:
	lbu  $a0, 0($s0)
	beqz $a0, rt_fmt_end
	addiu $s0, $s0, 1
	li   $v0, 37                    # '%'
	beq  $a0, $v0, rt_fmt_spec
	jal  rt_putc
	j    rt_fmt_loop
rt_fmt_spec:
	move $s2, $zero                 # flags: 1 '-', 2 '0', 4 '+', 8 ' ', 16 '#'
	move $s3, $zero                 # width
	li   $s4, -1                    # precision (-1 = not given)
	move $s5, $zero                 # length: 1 l, 2 ll, 3 h, 4 hh
rt_fmt_flags:
	lbu  $s6, 0($s0)
	li   $v0, 45                    # '-'
	beq  $s6, $v0, rt_fmt_fminus
	li   $v0, 48                    # '0'
	beq  $s6, $v0, rt_fmt_fzero
	li   $v0, 43                    # '+'
	beq  $s6, $v0, rt_fmt_fplus
	li   $v0, 32                    # ' '
	beq  $s6, $v0, rt_fmt_fspace
	li   $v0, 35                    # '#'
	beq  $s6, $v0, rt_fmt_fhash
	j    rt_fmt_width
rt_fmt_fminus:
	ori  $s2, $s2, 1
	j    rt_fmt_fnext
rt_fmt_fzero:
	ori  $s2, $s2, 2
	j    rt_fmt_fnext
rt_fmt_fplus:
	ori  $s2, $s2, 4
	j    rt_fmt_fnext
rt_fmt_fspace:
	ori  $s2, $s2, 8
	j    rt_fmt_fnext
rt_fmt_fhash:
	ori  $s2, $s2, 16
rt_fmt_fnext:
	addiu $s0, $s0, 1
	j    rt_fmt_flags
rt_fmt_width:
	li   $v0, 42                    # '*': width from the arguments
	bne  $s6, $v0, rt_fmt_wdig
	lw   $s3, 0($s1)
	addiu $s1, $s1, 4
	addiu $s0, $s0, 1
	bgez $s3, rt_fmt_prec
	ori  $s2, $s2, 1                # negative width = '-' flag
	subu $s3, $zero, $s3
	j    rt_fmt_prec
rt_fmt_wdig:
	lbu  $s6, 0($s0)
	addiu $v0, $s6, -48
	bltz $v0, rt_fmt_prec
	slti $v1, $v0, 10
	beqz $v1, rt_fmt_prec
	mul  $s3, $s3, 10
	addu $s3, $s3, $v0
	addiu $s0, $s0, 1
	j    rt_fmt_wdig
rt_fmt_prec:
	lbu  $s6, 0($s0)
	li   $v0, 46                    # '.'
	bne  $s6, $v0, rt_fmt_len
	addiu $s0, $s0, 1
	move $s4, $zero
	lbu  $s6, 0($s0)
	li   $v0, 42                    # '*'
	bne  $s6, $v0, rt_fmt_pdig
	lw   $s4, 0($s1)
	addiu $s1, $s1, 4
	addiu $s0, $s0, 1
	bgez $s4, rt_fmt_len
	li   $s4, -1
	j    rt_fmt_len
rt_fmt_pdig:
	lbu  $s6, 0($s0)
	addiu $v0, $s6, -48
	bltz $v0, rt_fmt_len
	slti $v1, $v0, 10
	beqz $v1, rt_fmt_len
	mul  $s4, $s4, 10
	addu $s4, $s4, $v0
	addiu $s0, $s0, 1
	j    rt_fmt_pdig
rt_fmt_len:
	lbu  $s6, 0($s0)
	li   $v0, 108                   # 'l'
	beq  $s6, $v0, rt_fmt_l
	li   $v0, 104                   # 'h'
	beq  $s6, $v0, rt_fmt_h
	li   $v0, 76                    # 'L'
	beq  $s6, $v0, rt_fmt_skiplen
	li   $v0, 122                   # 'z'
	beq  $s6, $v0, rt_fmt_skiplen
	j    rt_fmt_conv
rt_fmt_skiplen:
	addiu $s0, $s0, 1
	j    rt_fmt_conv
rt_fmt_l:
	addiu $s0, $s0, 1
	li   $s5, 1
	lbu  $s6, 0($s0)
	bne  $s6, $v0, rt_fmt_conv
	addiu $s0, $s0, 1
	li   $s5, 2                     # ll
	j    rt_fmt_conv
rt_fmt_h:
	addiu $s0, $s0, 1
	li   $s5, 3
	lbu  $s6, 0($s0)
	bne  $s6, $v0, rt_fmt_conv
	addiu $s0, $s0, 1
	li   $s5, 4                     # hh
rt_fmt_conv:
	lbu  $s6, 0($s0)                # conversion character
	beqz $s6, rt_fmt_end
	addiu $s0, $s0, 1
	sw   $zero, rt_f_sign
	sw   $zero, rt_f_prefix
	sw   $zero, rt_f_zeros
	li   $v0, 100                   # d
	beq  $s6, $v0, rt_fmt_signed
	li   $v0, 105                   # i
	beq  $s6, $v0, rt_fmt_signed
	li   $v0, 117                   # u
	beq  $s6, $v0, rt_fmt_unsigned
	li   $v0, 120                   # x
	beq  $s6, $v0, rt_fmt_unsigned
	li   $v0, 88                    # X
	beq  $s6, $v0, rt_fmt_unsigned
	li   $v0, 111                   # o
	beq  $s6, $v0, rt_fmt_unsigned
	li   $v0, 112                   # p
	beq  $s6, $v0, rt_fmt_pointer
	li   $v0, 99                    # c
	beq  $s6, $v0, rt_fmt_char
	li   $v0, 115                   # s
	beq  $s6, $v0, rt_fmt_string
	li   $v0, 102                   # f
	beq  $s6, $v0, rt_fmt_float
	li   $v0, 70                    # F
	beq  $s6, $v0, rt_fmt_float
	li   $v0, 101                   # e
	beq  $s6, $v0, rt_fmt_float
	li   $v0, 69                    # E
	beq  $s6, $v0, rt_fmt_float
	li   $v0, 103                   # g
	beq  $s6, $v0, rt_fmt_float
	li   $v0, 71                    # G
	beq  $s6, $v0, rt_fmt_float
	li   $v0, 110                   # n: nothing to print
	beq  $s6, $v0, rt_fmt_loop
	move $a0, $s6                   # '%%' or unknown: print the character
	jal  rt_putc
	j    rt_fmt_loop

# ---- integers: the value is put in ($a1,$a0) as 64 bits
rt_fmt_signed:
	li   $v0, 2
	bne  $s5, $v0, rt_fmt_s32
	addiu $s1, $s1, 7               # long long: 8-byte slot
	li   $v0, -8
	and  $s1, $s1, $v0
	lw   $a0, 0($s1)
	lw   $a1, 4($s1)
	addiu $s1, $s1, 8
	j    rt_fmt_sgn
rt_fmt_s32:
	lw   $a0, 0($s1)
	addiu $s1, $s1, 4
	li   $v0, 3
	bne  $s5, $v0, rt_fmt_s32b
	sll  $a0, $a0, 16               # h: short
	sra  $a0, $a0, 16
rt_fmt_s32b:
	li   $v0, 4
	bne  $s5, $v0, rt_fmt_s32c
	sll  $a0, $a0, 24               # hh: char
	sra  $a0, $a0, 24
rt_fmt_s32c:
	sra  $a1, $a0, 31
rt_fmt_sgn:
	bgez $a1, rt_fmt_spos
	li   $v0, 45                    # '-'
	sw   $v0, rt_f_sign
	sltu $v0, $zero, $a0            # value = -value
	subu $a0, $zero, $a0
	subu $a1, $zero, $a1
	subu $a1, $a1, $v0
	j    rt_fmt_dec
rt_fmt_spos:
	andi $v0, $s2, 4
	beqz $v0, rt_fmt_sp2
	li   $v0, 43                    # '+'
	sw   $v0, rt_f_sign
	j    rt_fmt_dec
rt_fmt_sp2:
	andi $v0, $s2, 8
	beqz $v0, rt_fmt_dec
	li   $v0, 32                    # ' '
	sw   $v0, rt_f_sign
rt_fmt_dec:
	li   $a2, 10
	j    rt_fmt_digits
rt_fmt_unsigned:
	li   $v0, 2
	bne  $s5, $v0, rt_fmt_u32
	addiu $s1, $s1, 7
	li   $v0, -8
	and  $s1, $s1, $v0
	lw   $a0, 0($s1)
	lw   $a1, 4($s1)
	addiu $s1, $s1, 8
	j    rt_fmt_base
rt_fmt_u32:
	lw   $a0, 0($s1)
	addiu $s1, $s1, 4
	move $a1, $zero
	li   $v0, 3
	bne  $s5, $v0, rt_fmt_u32b
	andi $a0, $a0, 0xffff
rt_fmt_u32b:
	li   $v0, 4
	bne  $s5, $v0, rt_fmt_base
	andi $a0, $a0, 0xff
rt_fmt_base:
	li   $a2, 10
	li   $v0, 117                   # u
	beq  $s6, $v0, rt_fmt_digits
	li   $a2, 8
	li   $v0, 111                   # o
	bne  $s6, $v0, rt_fmt_hex
	andi $v0, $s2, 16
	beqz $v0, rt_fmt_digits
	or   $v0, $a0, $a1
	beqz $v0, rt_fmt_digits
	la   $v0, rt_pfx_o
	sw   $v0, rt_f_prefix
	j    rt_fmt_digits
rt_fmt_hex:
	li   $a2, 16
	andi $v0, $s2, 16
	beqz $v0, rt_fmt_digits
	or   $v0, $a0, $a1
	beqz $v0, rt_fmt_digits
	la   $v0, rt_pfx_x
	li   $v1, 88
	bne  $s6, $v1, rt_fmt_hexp
	la   $v0, rt_pfx_X
rt_fmt_hexp:
	sw   $v0, rt_f_prefix
	j    rt_fmt_digits
rt_fmt_pointer:
	lw   $a0, 0($s1)
	addiu $s1, $s1, 4
	move $a1, $zero
	li   $a2, 16
	la   $v0, rt_pfx_x
	sw   $v0, rt_f_prefix
	li   $s6, 120
# digits of ($a1,$a0) in base $a2, written backwards before rt_nb_end
rt_fmt_digits:
	la   $s7, rt_nb_end             # $s7 = first digit
	move $a3, $zero                 # number of digits
	bnez $s4, rt_fmt_dloop          # precision 0 and value 0: no digits
	or   $v0, $a0, $a1
	beqz $v0, rt_fmt_dzero
rt_fmt_dloop:
	bnez $a1, rt_fmt_d64
	divu $a0, $a2                   # 32-bit value: hardware division
	mfhi $v0
	mflo $a0
	j    rt_fmt_dput
rt_fmt_d64:
	addiu $sp, $sp, -8
	sw   $a2, 0($sp)
	sw   $a3, 4($sp)
	move $a3, $zero                 # divide ($a1,$a0) by (0,$a2)
	jal  rt_udivmod64
	move $t6, $a0                   # remainder = the digit
	move $a0, $v0                   # quotient = the rest of the number
	move $a1, $v1
	lw   $a2, 0($sp)
	lw   $a3, 4($sp)
	addiu $sp, $sp, 8
	move $v0, $t6
rt_fmt_dput:
	la   $v1, rt_hex_lower
	li   $t6, 88
	bne  $s6, $t6, rt_fmt_dput2
	la   $v1, rt_hex_upper
rt_fmt_dput2:
	addu $v1, $v1, $v0
	lbu  $v1, 0($v1)
	addiu $s7, $s7, -1
	sb   $v1, 0($s7)
	addiu $a3, $a3, 1
	or   $v0, $a0, $a1
	bnez $v0, rt_fmt_dloop
rt_fmt_dzero:
	bltz $s4, rt_fmt_dprec          # precision: at least that many digits
	subu $v0, $s4, $a3
	blez $v0, rt_fmt_dprec
	sw   $v0, rt_f_zeros
rt_fmt_dprec:
	bltz $s4, rt_fmt_dfield         # a precision turns off the '0' flag
	li   $v0, -3
	and  $s2, $s2, $v0
rt_fmt_dfield:
	move $a0, $s7
	move $a1, $a3
	jal  rt_fmt_field
	j    rt_fmt_loop

# ---- %c
rt_fmt_char:
	lw   $v0, 0($s1)
	addiu $s1, $s1, 4
	la   $a0, rt_nb_end
	addiu $a0, $a0, -1
	sb   $v0, 0($a0)
	li   $a1, 1
	li   $v0, -3
	and  $s2, $s2, $v0
	jal  rt_fmt_field
	j    rt_fmt_loop

# ---- %s
rt_fmt_string:
	lw   $a0, 0($s1)
	addiu $s1, $s1, 4
	bnez $a0, rt_fmt_str1
	la   $a0, rt_null_str
rt_fmt_str1:
	move $a1, $zero                 # length, at most the precision
rt_fmt_strlen:
	bltz $s4, rt_fmt_str2
	beq  $a1, $s4, rt_fmt_str3
rt_fmt_str2:
	addu $v0, $a0, $a1
	lbu  $v0, 0($v0)
	beqz $v0, rt_fmt_str3
	addiu $a1, $a1, 1
	j    rt_fmt_strlen
rt_fmt_str3:
	li   $v0, -3
	and  $s2, $s2, $v0
	jal  rt_fmt_field
	j    rt_fmt_loop

# ---- %f (also used for %e and %g): [-]ddd.ddd with `precision` decimals
rt_fmt_float:
	addiu $s1, $s1, 7               # doubles take an 8-byte slot
	li   $v0, -8
	and  $s1, $s1, $v0
	lwc1 $f12, 0($s1)
	lwc1 $f13, 4($s1)
	addiu $s1, $s1, 8
	bgez $s4, rt_fmt_f0
	li   $s4, 6                     # default precision
rt_fmt_f0:
	slti $v0, $s4, 390
	bnez $v0, rt_fmt_f1
	li   $s4, 390
rt_fmt_f1:
	c.eq.d $f12, $f12               # NaN is not equal to itself
	bc1t rt_fmt_f2
	la   $a0, rt_nan_str
	li   $a1, 3
	li   $v0, -3
	and  $s2, $s2, $v0
	jal  rt_fmt_field
	j    rt_fmt_loop
rt_fmt_f2:
	mtc1 $zero, $f14
	cvt.d.w $f14, $f14
	c.lt.d $f12, $f14
	bc1f rt_fmt_fpos
	neg.d $f12, $f12
	li   $v0, 45
	sw   $v0, rt_f_sign
	j    rt_fmt_fround
rt_fmt_fpos:
	mfc1 $v0, $f13                  # -0.0 prints as -0.000000
	bgez $v0, rt_fmt_fpos2
	li   $v0, 45
	sw   $v0, rt_f_sign
	j    rt_fmt_fround
rt_fmt_fpos2:
	andi $v0, $s2, 4
	beqz $v0, rt_fmt_fsp
	li   $v0, 43
	sw   $v0, rt_f_sign
	j    rt_fmt_fround
rt_fmt_fsp:
	andi $v0, $s2, 8
	beqz $v0, rt_fmt_fround
	li   $v0, 32
	sw   $v0, rt_f_sign
rt_fmt_fround:
	la   $v0, rt_half               # x * 0.5 == x only for 0 and infinity
	lwc1 $f14, 0($v0)
	lwc1 $f15, 4($v0)
	mul.d $f14, $f12, $f14
	c.eq.d $f14, $f12
	bc1f rt_fmt_fok
	mtc1 $zero, $f14
	cvt.d.w $f14, $f14
	c.eq.d $f12, $f14
	bc1t rt_fmt_fok
	la   $a0, rt_inf_str
	li   $a1, 3
	li   $v0, -3
	and  $s2, $s2, $v0
	jal  rt_fmt_field
	j    rt_fmt_loop
rt_fmt_fok:
	move $t7, $zero                 # power of ten (%e)
	move $t8, $zero                 # style: bit 0 = exponent form, bit 1 = remove trailing zeros (%g)
	move $t9, $zero                 # 1 once a '.' is written
	ori  $v0, $s6, 32               # conversion in lower case
	li   $v1, 102                   # f
	beq  $v0, $v1, rt_fmt_fixed
	li   $v1, 101                   # e
	beq  $v0, $v1, rt_fmt_emode
	bnez $s4, rt_fmt_g1             # %g: precision = significant digits (at least 1)
	li   $s4, 1
rt_fmt_g1:
	jal  rt_fmt_norm                # exponent X of the value rounded to that many digits
	la   $v0, rt_half
	lwc1 $f8, 0($v0)
	lwc1 $f9, 4($v0)
	la   $v0, rt_ten
	lwc1 $f4, 0($v0)
	lwc1 $f5, 4($v0)
	addiu $v1, $s4, -1
rt_fmt_g2:
	blez $v1, rt_fmt_g3
	div.d $f8, $f8, $f4
	addiu $v1, $v1, -1
	j    rt_fmt_g2
rt_fmt_g3:
	add.d $f8, $f2, $f8
	move $a0, $t7
	c.le.d $f4, $f8
	bc1f rt_fmt_g4
	addiu $a0, $a0, 1
rt_fmt_g4:
	li   $t8, 2
	slti $v1, $a0, -4               # X < -4 or X >= precision: exponent form
	bnez $v1, rt_fmt_gexp
	bge  $a0, $s4, rt_fmt_gexp
	subu $s4, $s4, $a0              # otherwise %f with precision - 1 - X decimals
	addiu $s4, $s4, -1
	j    rt_fmt_fixed
rt_fmt_gexp:
	addiu $s4, $s4, -1
rt_fmt_emode:
	ori  $t8, $t8, 1
	jal  rt_fmt_norm                # x = m * 10^e, 1 <= m < 10
	mov.d $f12, $f2
rt_fmt_fixed:
	la   $v0, rt_half               # x += 0.5 / 10^precision  (rounding)
	lwc1 $f14, 0($v0)
	lwc1 $f15, 4($v0)
	la   $v0, rt_ten
	lwc1 $f16, 0($v0)
	lwc1 $f17, 4($v0)
	move $v1, $s4
rt_fmt_fr:
	blez $v1, rt_fmt_fr2
	div.d $f14, $f14, $f16
	addiu $v1, $v1, -1
	j    rt_fmt_fr
rt_fmt_fr2:
	add.d $f12, $f12, $f14
	andi $v0, $t8, 1                # exponent form: rounding may give 10.0
	beqz $v0, rt_fmt_fr3
	c.le.d $f16, $f12
	bc1f rt_fmt_fr3
	div.d $f12, $f12, $f16
	addiu $t7, $t7, 1
rt_fmt_fr3:
	la   $v0, rt_two32              # 2^64 or more: digits from the scaled value
	lwc1 $f14, 0($v0)
	lwc1 $f15, 4($v0)
	mul.d $f14, $f14, $f14
	c.le.d $f14, $f12
	bc1f rt_fmt_fsmall
	jal  rt_fmt_norm                # x = m * 10^e
	addiu $a3, $t7, 1               # e + 1 integer digits
	la   $s7, rt_nb_end
	subu $s7, $s7, $a3
	move $v1, $s7
	move $a0, $a3
rt_fmt_big1:
	trunc.w.d $f6, $f2
	mfc1 $a1, $f6
	cvt.d.w $f6, $f6
	sub.d $f2, $f2, $f6
	mul.d $f2, $f2, $f4
	addiu $a1, $a1, 48
	sb   $a1, 0($v1)
	addiu $v1, $v1, 1
	addiu $a0, $a0, -1
	bgtz $a0, rt_fmt_big1
	la   $a2, rt_numbuf             # the decimals are 0
	move $a0, $s4
	li   $a1, 48
rt_fmt_big2:
	blez $a0, rt_fmt_big3
	sb   $a1, 0($a2)
	addiu $a2, $a2, 1
	addiu $a0, $a0, -1
	j    rt_fmt_big2
rt_fmt_big3:
	sb   $zero, 0($a2)
	j    rt_fmt_fintdone
rt_fmt_fsmall:
	mov.d $f8, $f12                 # keep x in $f8 (rt_d2ull changes $f12-$f19)
	jal  rt_d2ull                   # integer part
	move $a0, $v0
	move $a1, $v1
	mtc1 $v0, $f10                  # x - integer part = fraction
	cvt.d.w $f10, $f10
	la   $v0, rt_two32
	lwc1 $f14, 0($v0)
	lwc1 $f15, 4($v0)
	bgez $a0, rt_fmt_fi1
	add.d $f10, $f10, $f14
rt_fmt_fi1:
	mtc1 $a1, $f16
	cvt.d.w $f16, $f16
	mul.d $f16, $f16, $f14
	add.d $f10, $f10, $f16
	sub.d $f10, $f8, $f10           # $f10 = fraction in [0, 1)
	la   $s7, rt_numbuf             # fraction digits go to the start of the buffer
	move $v1, $s4
	la   $v0, rt_ten
	lwc1 $f16, 0($v0)
	lwc1 $f17, 4($v0)
rt_fmt_ffrac:
	blez $v1, rt_fmt_ffrac2
	mul.d $f10, $f10, $f16
	trunc.w.d $f18, $f10
	mfc1 $a2, $f18
	mtc1 $a2, $f18
	cvt.d.w $f18, $f18
	sub.d $f10, $f10, $f18
	addiu $a2, $a2, 48
	sb   $a2, 0($s7)
	addiu $s7, $s7, 1
	addiu $v1, $v1, -1
	j    rt_fmt_ffrac
rt_fmt_ffrac2:
	sb   $zero, 0($s7)              # end of the fraction digits
	la   $s7, rt_nb_end             # integer digits, backwards from the end
	move $a3, $zero
	li   $a2, 10
rt_fmt_fint:
	bnez $a1, rt_fmt_fint64
	divu $a0, $a2
	mfhi $v0
	mflo $a0
	j    rt_fmt_fint2
rt_fmt_fint64:
	addiu $sp, $sp, -8
	sw   $a3, 0($sp)
	move $a3, $zero
	jal  rt_udivmod64
	move $a2, $a0                   # remainder
	move $a0, $v0
	move $a1, $v1
	move $v0, $a2
	li   $a2, 10
	lw   $a3, 0($sp)
	addiu $sp, $sp, 8
rt_fmt_fint2:
	addiu $v0, $v0, 48
	addiu $s7, $s7, -1
	sb   $v0, 0($s7)
	addiu $a3, $a3, 1
	or   $v0, $a0, $a1
	bnez $v0, rt_fmt_fint
rt_fmt_fintdone:
	la   $v0, rt_nb_end             # append '.' and the fraction after the integer digits
	bnez $s4, rt_fmt_fdot
	andi $v1, $s2, 16
	beqz $v1, rt_fmt_fdone
rt_fmt_fdot:
	li   $t9, 1
	li   $v1, 46
	sb   $v1, 0($v0)
	addiu $v0, $v0, 1
	addiu $a3, $a3, 1
	la   $a0, rt_numbuf
rt_fmt_fcopy:
	lbu  $v1, 0($a0)
	beqz $v1, rt_fmt_fdone
	sb   $v1, 0($v0)
	addiu $v0, $v0, 1
	addiu $a0, $a0, 1
	addiu $a3, $a3, 1
	j    rt_fmt_fcopy
rt_fmt_fdone:
	andi $v1, $t8, 2                # %g: remove trailing zeros (and the '.')
	beqz $v1, rt_fmt_fexp
	andi $v1, $s2, 16
	bnez $v1, rt_fmt_fexp
	beqz $t9, rt_fmt_fexp
rt_fmt_strip:
	lbu  $v1, -1($v0)
	li   $a2, 48
	bne  $v1, $a2, rt_fmt_strip2
	addiu $v0, $v0, -1
	addiu $a3, $a3, -1
	j    rt_fmt_strip
rt_fmt_strip2:
	li   $a2, 46
	bne  $v1, $a2, rt_fmt_fexp
	addiu $v0, $v0, -1
	addiu $a3, $a3, -1
rt_fmt_fexp:
	andi $v1, $t8, 1                # exponent form: e+dd
	beqz $v1, rt_fmt_fout
	li   $v1, 101
	andi $a2, $s6, 32
	bnez $a2, rt_fmt_fe1
	li   $v1, 69                    # E / G
rt_fmt_fe1:
	sb   $v1, 0($v0)
	li   $v1, 43
	bgez $t7, rt_fmt_fe2
	li   $v1, 45
	subu $t7, $zero, $t7
rt_fmt_fe2:
	sb   $v1, 1($v0)
	addiu $v0, $v0, 2
	addiu $a3, $a3, 2
	li   $a2, 100
	blt  $t7, $a2, rt_fmt_fe3
	div  $t7, $a2                   # three digits
	mflo $v1
	mfhi $t7
	addiu $v1, $v1, 48
	sb   $v1, 0($v0)
	addiu $v0, $v0, 1
	addiu $a3, $a3, 1
rt_fmt_fe3:
	li   $a2, 10
	div  $t7, $a2
	mflo $v1
	mfhi $a2
	addiu $v1, $v1, 48
	addiu $a2, $a2, 48
	sb   $v1, 0($v0)
	sb   $a2, 1($v0)
	addiu $a3, $a3, 2
rt_fmt_fout:
	move $a0, $s7
	move $a1, $a3
	jal  rt_fmt_field
	j    rt_fmt_loop

rt_fmt_norm:                        # $f2 = $f12 scaled into [1, 10), $t7 = the power of ten
	mov.d $f2, $f12
	move $t7, $zero
	mtc1 $zero, $f4
	cvt.d.w $f4, $f4
	c.eq.d $f2, $f4
	bc1t rt_fmt_norm3               # 0 stays 0
	la   $v0, rt_ten
	lwc1 $f4, 0($v0)
	lwc1 $f5, 4($v0)
	li   $v1, 1
	mtc1 $v1, $f6
	cvt.d.w $f6, $f6
rt_fmt_norm1:
	c.le.d $f4, $f2
	bc1f rt_fmt_norm2
	div.d $f2, $f2, $f4
	addiu $t7, $t7, 1
	j    rt_fmt_norm1
rt_fmt_norm2:
	c.lt.d $f2, $f6
	bc1f rt_fmt_norm3
	mul.d $f2, $f2, $f4
	addiu $t7, $t7, -1
	j    rt_fmt_norm2
rt_fmt_norm3:
	jr   $ra

rt_fmt_end:
	lw   $v0, rt_out_count
	lw   $ra, 0($sp)
	lw   $s0, 4($sp)
	lw   $s1, 8($sp)
	lw   $s2, 12($sp)
	lw   $s3, 16($sp)
	lw   $s4, 20($sp)
	lw   $s5, 24($sp)
	lw   $s6, 28($sp)
	lw   $s7, 32($sp)
	addiu $sp, $sp, 40
	jr   $ra

# rt_fmt_field: prints one field: [spaces][sign][prefix][zeros][text][spaces]
#   $a0 = text, $a1 = its length; $s2 = flags, $s3 = width;
#   rt_f_sign, rt_f_prefix, rt_f_zeros as set by the conversion
rt_fmt_field:
	addiu $sp, $sp, -24
	sw   $ra, 0($sp)
	sw   $a0, 4($sp)
	sw   $a1, 8($sp)
	move $a2, $a1                   # total length
	lw   $v0, rt_f_sign
	beqz $v0, rt_ff1
	addiu $a2, $a2, 1
rt_ff1:
	lw   $v0, rt_f_prefix
	beqz $v0, rt_ff3
rt_ff2:
	lbu  $v1, 0($v0)
	beqz $v1, rt_ff3
	addiu $a2, $a2, 1
	addiu $v0, $v0, 1
	j    rt_ff2
rt_ff3:
	lw   $v0, rt_f_zeros
	addu $a2, $a2, $v0
	subu $a3, $s3, $a2              # padding needed
	sw   $a3, 12($sp)
	andi $v0, $s2, 3                # neither '-' nor '0': spaces first
	bnez $v0, rt_ff5
rt_ff4:
	blez $a3, rt_ff5
	li   $a0, 32
	jal  rt_putc
	addiu $a3, $a3, -1
	j    rt_ff4
rt_ff5:
	lw   $a0, rt_f_sign
	beqz $a0, rt_ff6
	jal  rt_putc
rt_ff6:
	lw   $v0, rt_f_prefix
	beqz $v0, rt_ff8
	sw   $v0, 16($sp)
rt_ff7:
	lw   $v0, 16($sp)
	lbu  $a0, 0($v0)
	beqz $a0, rt_ff8
	jal  rt_putc
	lw   $v0, 16($sp)
	addiu $v0, $v0, 1
	sw   $v0, 16($sp)
	j    rt_ff7
rt_ff8:
	andi $v0, $s2, 1                # '0' flag without '-': zeros fill the width
	bnez $v0, rt_ff10
	andi $v0, $s2, 2
	beqz $v0, rt_ff10
	lw   $a3, 12($sp)
rt_ff9:
	blez $a3, rt_ff10
	li   $a0, 48
	jal  rt_putc
	addiu $a3, $a3, -1
	j    rt_ff9
rt_ff10:
	lw   $a3, rt_f_zeros
rt_ff11:
	blez $a3, rt_ff12
	li   $a0, 48
	jal  rt_putc
	addiu $a3, $a3, -1
	j    rt_ff11
rt_ff12:
	lw   $a2, 4($sp)                # the text itself
	lw   $a3, 8($sp)
rt_ff13:
	blez $a3, rt_ff14
	lbu  $a0, 0($a2)
	jal  rt_putc
	addiu $a2, $a2, 1
	addiu $a3, $a3, -1
	j    rt_ff13
rt_ff14:
	andi $v0, $s2, 1                # '-': spaces after
	beqz $v0, rt_ff16
	lw   $a3, 12($sp)
rt_ff15:
	blez $a3, rt_ff16
	li   $a0, 32
	jal  rt_putc
	addiu $a3, $a3, -1
	j    rt_ff15
rt_ff16:
	lw   $ra, 0($sp)
	addiu $sp, $sp, 24
	jr   $ra
)ASM"};


// ---------------------------------------------------------------------------
// printf family. The arguments are on the stack; the variable ones start
// right after the format string.
// ---------------------------------------------------------------------------
const Routine R_PRINTF = {"rt_printf", {"rt_format"}, R"ASM(
rt_printf:                          # printf(format, ...)
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	sw   $zero, rt_out_mode         # to the console
	lw   $a0, 8($sp)
	addiu $a1, $sp, 12
	jal  rt_format
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_SPRINTF = {"rt_sprintf", {"rt_format"}, R"ASM(
rt_sprintf:                         # sprintf(buffer, format, ...)
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	li   $v0, 2
	sw   $v0, rt_out_mode           # into a string
	lw   $v0, 8($sp)
	sw   $v0, rt_out_ptr
	lw   $a0, 12($sp)
	addiu $a1, $sp, 16
	jal  rt_format
	lw   $v1, rt_out_ptr
	sb   $zero, 0($v1)              # end of the string
	sw   $zero, rt_out_mode
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_PUTS = {"rt_puts", {}, R"ASM(
rt_puts:                            # puts(s): the string and a newline
	lw   $a0, 0($sp)
	li   $v0, 4
	syscall
	li   $a0, 10
	li   $v0, 11
	syscall
	li   $v0, 1
	jr   $ra
)ASM"};

const Routine R_PUTCHAR = {"rt_putchar", {}, R"ASM(
rt_putchar:                         # putchar(c)
	lw   $a0, 0($sp)
	andi $a0, $a0, 0xff
	li   $v0, 11
	syscall
	move $v0, $a0
	jr   $ra
)ASM"};

// ---------------------------------------------------------------------------
// Input: every character comes from rt_getc, which reads the console (one
// line at a time) or a string (sscanf, atof).
// Note: MARS stops the program if it has to read past the end of its input.
// ---------------------------------------------------------------------------
const Routine R_GETC = {"rt_getc", {}, R"ASM(
	.data
rt_in_mode:	.word 0             # 0 console, 2 string
rt_in_ptr:	.word 0
rt_in_back:	.word -2            # character pushed back (console), -2 = none
rt_in_eof:	.word 0
rt_line_pos:	.word 0
rt_line_len:	.word 0
rt_line:	.space 1024
	.text
# rt_getc: $v0 = next character, -1 at the end. Keeps every register except $v0, $v1.
rt_getc:
	addiu $sp, $sp, -16
	sw   $a0, 0($sp)
	sw   $a1, 4($sp)
	sw   $a2, 8($sp)
	lw   $v1, rt_in_mode
	beqz $v1, rt_getc_console
	lw   $v1, rt_in_ptr             # from a string (sscanf, atof)
	lbu  $v0, 0($v1)
	beqz $v0, rt_getc_eof
	addiu $v1, $v1, 1
	sw   $v1, rt_in_ptr
	j    rt_getc_done
rt_getc_console:
	lw   $v0, rt_in_back
	li   $v1, -2
	beq  $v0, $v1, rt_getc_line
	sw   $v1, rt_in_back
	j    rt_getc_done
rt_getc_line:
	lw   $v0, rt_line_pos
	lw   $v1, rt_line_len
	blt  $v0, $v1, rt_getc_have
	la   $a0, rt_line               # read the next line
	li   $a1, 1024
	li   $v0, 8
	syscall
	la   $a0, rt_line
	move $v1, $zero
rt_getc_len:
	addu $a1, $a0, $v1
	lbu  $a1, 0($a1)
	beqz $a1, rt_getc_len2
	addiu $v1, $v1, 1
	j    rt_getc_len
rt_getc_len2:
	sw   $v1, rt_line_len
	sw   $zero, rt_line_pos
	beqz $v1, rt_getc_eof
	move $v0, $zero
rt_getc_have:
	la   $a0, rt_line
	addu $a0, $a0, $v0
	addiu $v0, $v0, 1
	sw   $v0, rt_line_pos
	lbu  $v0, 0($a0)
	j    rt_getc_done
rt_getc_eof:
	li   $v0, 1
	sw   $v0, rt_in_eof
	li   $v0, -1
rt_getc_done:
	lw   $a0, 0($sp)
	lw   $a1, 4($sp)
	lw   $a2, 8($sp)
	addiu $sp, $sp, 16
	jr   $ra

# rt_ungetc: gives the character in $a0 back to the input. Keeps all registers but $v0, $v1.
rt_ungetc:
	bltz $a0, rt_ungetc_done
	lw   $v1, rt_in_mode
	beqz $v1, rt_ungetc_console
	lw   $v1, rt_in_ptr
	addiu $v1, $v1, -1
	sw   $v1, rt_in_ptr
	jr   $ra
rt_ungetc_console:
	sw   $a0, rt_in_back
rt_ungetc_done:
	jr   $ra
)ASM"};

const Routine R_READDOUBLE = {"rt_read_double", {"rt_getc"}, R"ASM(
	.data
	.align 3
rt_rd_ten:	.double 10.0
	.text
# rt_read_double: reads [+-]digits[.digits][e[+-]digits]
#   out: $f0 = value, $v0 = 1 if a number was read (0 if not)
# Uses $t0-$t5 and $f0-$f10.
rt_read_double:
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	move $t0, $zero                 # negative?
	move $t1, $zero                 # digits seen
	move $t2, $zero                 # power of ten to apply
	mtc1 $zero, $f0
	cvt.d.w $f0, $f0                # value = 0
	la   $t3, rt_rd_ten
	lwc1 $f2, 0($t3)
	lwc1 $f3, 4($t3)
	jal  rt_getc
	li   $t3, 45                    # '-'
	bne  $v0, $t3, rt_rd_plus
	li   $t0, 1
	jal  rt_getc
	j    rt_rd_int
rt_rd_plus:
	li   $t3, 43                    # '+'
	bne  $v0, $t3, rt_rd_int
	jal  rt_getc
rt_rd_int:
	addiu $t3, $v0, -48
	bltz $t3, rt_rd_dot
	slti $t4, $t3, 10
	beqz $t4, rt_rd_dot
	mul.d $f0, $f0, $f2             # value = value * 10 + digit
	mtc1 $t3, $f4
	cvt.d.w $f4, $f4
	add.d $f0, $f0, $f4
	addiu $t1, $t1, 1
	jal  rt_getc
	j    rt_rd_int
rt_rd_dot:
	li   $t3, 46                    # '.'
	bne  $v0, $t3, rt_rd_exp
	jal  rt_getc
rt_rd_frac:
	addiu $t3, $v0, -48
	bltz $t3, rt_rd_exp
	slti $t4, $t3, 10
	beqz $t4, rt_rd_exp
	mul.d $f0, $f0, $f2
	mtc1 $t3, $f4
	cvt.d.w $f4, $f4
	add.d $f0, $f0, $f4
	addiu $t1, $t1, 1
	addiu $t2, $t2, -1              # one more decimal
	jal  rt_getc
	j    rt_rd_frac
rt_rd_exp:
	beqz $t1, rt_rd_fail
	li   $t3, 101                   # 'e'
	beq  $v0, $t3, rt_rd_e
	li   $t3, 69                    # 'E'
	bne  $v0, $t3, rt_rd_scale
rt_rd_e:
	jal  rt_getc
	move $t4, $zero                 # exponent sign
	li   $t3, 45
	bne  $v0, $t3, rt_rd_eplus
	li   $t4, 1
	jal  rt_getc
	j    rt_rd_edig
rt_rd_eplus:
	li   $t3, 43
	bne  $v0, $t3, rt_rd_edig
	jal  rt_getc
rt_rd_edig:
	move $t5, $zero
rt_rd_eloop:
	addiu $t3, $v0, -48
	bltz $t3, rt_rd_eend
	slti $a0, $t3, 10
	beqz $a0, rt_rd_eend
	mul  $t5, $t5, 10
	addu $t5, $t5, $t3
	jal  rt_getc
	j    rt_rd_eloop
rt_rd_eend:
	beqz $t4, rt_rd_eadd
	subu $t5, $zero, $t5
rt_rd_eadd:
	addu $t2, $t2, $t5
rt_rd_scale:
	move $a0, $v0                   # the character after the number goes back
	jal  rt_ungetc
	li   $t3, 1                     # 10^|power|
	mtc1 $t3, $f6
	cvt.d.w $f6, $f6
	move $t3, $t2
	bgez $t3, rt_rd_p1
	subu $t3, $zero, $t3
rt_rd_p1:
	blez $t3, rt_rd_p2
	mul.d $f6, $f6, $f2
	addiu $t3, $t3, -1
	j    rt_rd_p1
rt_rd_p2:
	bltz $t2, rt_rd_div
	mul.d $f0, $f0, $f6
	j    rt_rd_sign
rt_rd_div:
	div.d $f0, $f0, $f6
rt_rd_sign:
	beqz $t0, rt_rd_ok
	neg.d $f0, $f0
rt_rd_ok:
	li   $v0, 1
	j    rt_rd_ret
rt_rd_fail:
	move $a0, $v0
	jal  rt_ungetc
	move $v0, $zero
rt_rd_ret:
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_SCAN = {"rt_scan", {"rt_getc", "rt_read_double"}, R"ASM(
# rt_scan: the scanf engine.
#   in : $a0 = format, $a1 = address of the first pointer argument
#   out: $v0 = number of values stored (-1 if the input ended first)
# Supports %d %i %u %x %c %s %f %e %g %lf %lld %hd %hhd %% and %*d (skip).
# Long, because it is one loop over the format with a case per conversion.
rt_scan:
	addiu $sp, $sp, -40
	sw   $ra, 0($sp)
	sw   $s0, 4($sp)
	sw   $s1, 8($sp)
	sw   $s2, 12($sp)
	sw   $s3, 16($sp)
	sw   $s4, 20($sp)
	sw   $s5, 24($sp)
	sw   $s6, 28($sp)
	sw   $s7, 32($sp)
	move $s0, $a0                   # format
	move $s1, $a1                   # pointers
	move $s2, $zero                 # values stored
	li   $s7, 0                     # 1 once the input ended
rt_sc_loop:
	lbu  $t0, 0($s0)
	beqz $t0, rt_sc_end
	addiu $s0, $s0, 1
	move $a0, $t0
	jal  rt_isspace_c
	beqz $v0, rt_sc_notspace
	jal  rt_sc_skipws               # white space matches any amount of it
	j    rt_sc_loop
rt_sc_notspace:
	li   $t1, 37                    # '%'
	beq  $t0, $t1, rt_sc_spec
rt_sc_literal:
	jal  rt_getc                    # an ordinary character must match
	bltz $v0, rt_sc_eof
	beq  $v0, $t0, rt_sc_loop
	move $a0, $v0
	jal  rt_ungetc
	j    rt_sc_end
rt_sc_spec:
	move $s3, $zero                 # width (0 = no limit)
	move $s4, $zero                 # length: 1 l, 2 ll, 3 h, 4 hh
	move $s5, $zero                 # 1 = '*': read but do not store
	lbu  $t0, 0($s0)
	li   $t1, 42
	bne  $t0, $t1, rt_sc_width
	li   $s5, 1
	addiu $s0, $s0, 1
rt_sc_width:
	lbu  $t0, 0($s0)
	addiu $t1, $t0, -48
	bltz $t1, rt_sc_len
	slti $t2, $t1, 10
	beqz $t2, rt_sc_len
	mul  $s3, $s3, 10
	addu $s3, $s3, $t1
	addiu $s0, $s0, 1
	j    rt_sc_width
rt_sc_len:
	lbu  $t0, 0($s0)
	li   $t1, 108                   # l
	bne  $t0, $t1, rt_sc_h
	addiu $s0, $s0, 1
	li   $s4, 1
	lbu  $t0, 0($s0)
	bne  $t0, $t1, rt_sc_conv
	addiu $s0, $s0, 1
	li   $s4, 2
	j    rt_sc_conv
rt_sc_h:
	li   $t1, 104                   # h
	bne  $t0, $t1, rt_sc_L
	addiu $s0, $s0, 1
	li   $s4, 3
	lbu  $t0, 0($s0)
	bne  $t0, $t1, rt_sc_conv
	addiu $s0, $s0, 1
	li   $s4, 4
	j    rt_sc_conv
rt_sc_L:
	li   $t1, 76                    # L (long double, read as double)
	bne  $t0, $t1, rt_sc_conv
	addiu $s0, $s0, 1
	li   $s4, 1
rt_sc_conv:
	lbu  $s6, 0($s0)
	beqz $s6, rt_sc_end
	addiu $s0, $s0, 1
	li   $t1, 37                    # %%
	bne  $s6, $t1, rt_sc_c
	jal  rt_sc_skipws
	move $t0, $s6
	j    rt_sc_literal
rt_sc_c:
	li   $t1, 99                    # %c: no white space skipped
	bne  $s6, $t1, rt_sc_s
	bnez $s3, rt_sc_c1
	li   $s3, 1
rt_sc_c1:
	move $t3, $zero
	bnez $s5, rt_sc_c2              # %*c: nothing is stored
	jal  rt_sc_target
	move $t3, $v0
rt_sc_c2:
	jal  rt_getc
	bltz $v0, rt_sc_eof
	bnez $s5, rt_sc_c3
	sb   $v0, 0($t3)
	addiu $t3, $t3, 1
rt_sc_c3:
	addiu $s3, $s3, -1
	bgtz $s3, rt_sc_c2
	j    rt_sc_stored
rt_sc_s:
	li   $t1, 115                   # %s: a word
	bne  $s6, $t1, rt_sc_num
	jal  rt_sc_skipws
	move $t3, $zero
	bnez $s5, rt_sc_s0              # %*s: nothing is stored
	jal  rt_sc_target
	move $t3, $v0
rt_sc_s0:
	jal  rt_getc
	bltz $v0, rt_sc_eof
rt_sc_s1:
	bltz $v0, rt_sc_s2
	move $a0, $v0
	jal  rt_isspace_c
	bnez $v0, rt_sc_s2u
	bnez $s5, rt_sc_s1b
	sb   $a0, 0($t3)
	addiu $t3, $t3, 1
rt_sc_s1b:
	addiu $s3, $s3, -1
	beqz $s3, rt_sc_s2
	jal  rt_getc
	j    rt_sc_s1
rt_sc_s2u:
	jal  rt_ungetc
rt_sc_s2:
	bnez $s5, rt_sc_stored
	sb   $zero, 0($t3)
	j    rt_sc_stored
rt_sc_num:
	li   $t1, 102                   # f e g E G: floating point
	beq  $s6, $t1, rt_sc_float
	li   $t1, 101
	beq  $s6, $t1, rt_sc_float
	li   $t1, 103
	beq  $s6, $t1, rt_sc_float
	li   $t1, 69
	beq  $s6, $t1, rt_sc_float
	li   $t1, 71
	beq  $s6, $t1, rt_sc_float
	jal  rt_sc_skipws               # integers: %d %i %u %x
	move $t4, $zero                 # value (high, low) = ($t5, $t4)
	move $t5, $zero
	move $t6, $zero                 # negative?
	move $t7, $zero                 # digits read
	li   $t8, 10                    # base
	li   $t1, 120
	bne  $s6, $t1, rt_sc_n0
	li   $t8, 16
rt_sc_n0:
	jal  rt_getc
	bltz $v0, rt_sc_eof
	li   $t1, 45
	bne  $v0, $t1, rt_sc_n1
	li   $t6, 1
	jal  rt_getc
	j    rt_sc_ndig
rt_sc_n1:
	li   $t1, 43
	bne  $v0, $t1, rt_sc_ndig
	jal  rt_getc
rt_sc_ndig:
	move $t1, $v0                   # value of the digit, or not a digit
	addiu $t1, $t1, -48
	bltz $t1, rt_sc_nhex
	slti $t2, $t1, 10
	bnez $t2, rt_sc_nacc
rt_sc_nhex:
	li   $t2, 16
	bne  $t8, $t2, rt_sc_nend
	ori  $t1, $v0, 32               # lower case
	addiu $t1, $t1, -97
	bltz $t1, rt_sc_nend
	slti $t2, $t1, 6
	beqz $t2, rt_sc_nend
	addiu $t1, $t1, 10
rt_sc_nacc:
	multu $t4, $t8                  # value = value * base + digit (64 bits)
	mflo $t2
	mfhi $t9
	mul  $t5, $t5, $t8
	addu $t5, $t5, $t9
	addu $t4, $t2, $t1
	sltu $t9, $t4, $t2
	addu $t5, $t5, $t9
	addiu $t7, $t7, 1
	jal  rt_getc
	j    rt_sc_ndig
rt_sc_nend:
	move $a0, $v0
	jal  rt_ungetc
	beqz $t7, rt_sc_end             # no digits: stop
	beqz $t6, rt_sc_nstore
	sltu $t9, $zero, $t4            # negative
	subu $t4, $zero, $t4
	subu $t5, $zero, $t5
	subu $t5, $t5, $t9
rt_sc_nstore:
	bnez $s5, rt_sc_stored
	jal  rt_sc_target
	li   $t1, 2
	bne  $s4, $t1, rt_sc_ns1
	sw   $t4, 0($v0)                # long long
	sw   $t5, 4($v0)
	j    rt_sc_stored
rt_sc_ns1:
	li   $t1, 3
	bne  $s4, $t1, rt_sc_ns2
	sh   $t4, 0($v0)                # short
	j    rt_sc_stored
rt_sc_ns2:
	li   $t1, 4
	bne  $s4, $t1, rt_sc_ns3
	sb   $t4, 0($v0)                # char
	j    rt_sc_stored
rt_sc_ns3:
	sw   $t4, 0($v0)
	j    rt_sc_stored
rt_sc_float:
	jal  rt_sc_skipws
	jal  rt_getc
	bltz $v0, rt_sc_eof
	move $a0, $v0
	jal  rt_ungetc
	jal  rt_read_double
	beqz $v0, rt_sc_end
	bnez $s5, rt_sc_stored
	jal  rt_sc_target
	bnez $s4, rt_sc_fdouble
	cvt.s.d $f0, $f0                # %f: float
	swc1 $f0, 0($v0)
	j    rt_sc_stored
rt_sc_fdouble:
	swc1 $f0, 0($v0)                # %lf: double
	swc1 $f1, 4($v0)
rt_sc_stored:
	bnez $s5, rt_sc_loop
	addiu $s2, $s2, 1
	j    rt_sc_loop
rt_sc_eof:
	bnez $s2, rt_sc_end
	li   $s2, -1                    # input ended before anything was read
rt_sc_end:
	move $v0, $s2
	lw   $ra, 0($sp)
	lw   $s0, 4($sp)
	lw   $s1, 8($sp)
	lw   $s2, 12($sp)
	lw   $s3, 16($sp)
	lw   $s4, 20($sp)
	lw   $s5, 24($sp)
	lw   $s6, 28($sp)
	lw   $s7, 32($sp)
	addiu $sp, $sp, 40
	jr   $ra

rt_sc_target:                       # $v0 = next pointer argument
	lw   $v0, 0($s1)
	addiu $s1, $s1, 4
	jr   $ra

rt_sc_skipws:                       # skips white space in the input
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
rt_sc_ws:
	jal  rt_getc
	move $a0, $v0
	bltz $a0, rt_sc_ws2
	jal  rt_isspace_c
	bnez $v0, rt_sc_ws
	jal  rt_ungetc
rt_sc_ws2:
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra

rt_isspace_c:                       # $v0 = 1 if $a0 is ' ' \t \n \v \f \r
	li   $v0, 32
	beq  $a0, $v0, rt_issp_yes
	addiu $v0, $a0, -9
	bltz $v0, rt_issp_no
	slti $v0, $v0, 5
	jr   $ra
rt_issp_yes:
	li   $v0, 1
	jr   $ra
rt_issp_no:
	move $v0, $zero
	jr   $ra
)ASM"};

const Routine R_SCANF = {"rt_scanf", {"rt_scan"}, R"ASM(
rt_scanf:                           # scanf(format, ...)
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	sw   $zero, rt_in_mode
	lw   $a0, 8($sp)
	addiu $a1, $sp, 12
	jal  rt_scan
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_SSCANF = {"rt_sscanf", {"rt_scan"}, R"ASM(
rt_sscanf:                          # sscanf(string, format, ...)
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	li   $v0, 2
	sw   $v0, rt_in_mode
	lw   $v0, 8($sp)
	sw   $v0, rt_in_ptr
	lw   $a0, 12($sp)
	addiu $a1, $sp, 16
	jal  rt_scan
	sw   $zero, rt_in_mode
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_GETCHAR = {"rt_getchar", {"rt_getc"}, R"ASM(
rt_getchar:                         # getchar()
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	sw   $zero, rt_in_mode
	jal  rt_getc
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_GETS = {"rt_gets", {"rt_getc"}, R"ASM(
rt_gets:                            # gets(buffer): one line, without the newline
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	sw   $zero, rt_in_mode
	lw   $t0, 8($sp)
	move $t1, $t0
rt_gets_loop:
	jal  rt_getc
	bltz $v0, rt_gets_end
	li   $t2, 10
	beq  $v0, $t2, rt_gets_end
	sb   $v0, 0($t1)
	addiu $t1, $t1, 1
	j    rt_gets_loop
rt_gets_end:
	sb   $zero, 0($t1)
	move $v0, $t0
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

// ---------------------------------------------------------------------------
// Dynamic memory. Memory comes from the MARS heap (sbrk, system call 9).
// Each block starts 8-byte aligned and keeps its size just before it, for
// realloc. free() does not give memory back (the heap only grows).
// ---------------------------------------------------------------------------
const Routine R_ALLOC = {"rt_alloc", {}, R"ASM(
rt_alloc:                           # $v0 = new block of $a0 bytes, filled with 0
	move $v1, $a0
	addiu $a0, $a0, 23              # size rounded up to 8, + 16 for alignment and the size word
	li   $v0, -8
	and  $a0, $a0, $v0
	li   $v0, 9                     # sbrk (MARS clears new heap memory)
	syscall
	addiu $v0, $v0, 15
	li   $a0, -8
	and  $v0, $v0, $a0              # 8-byte aligned start
	sw   $v1, -4($v0)               # size of the block
	jr   $ra
)ASM"};

const Routine R_MALLOC = {"rt_malloc", {"rt_alloc"}, R"ASM(
rt_malloc:                          # malloc(n)
	lw   $a0, 0($sp)
	j    rt_alloc
)ASM"};

const Routine R_CALLOC = {"rt_calloc", {"rt_alloc"}, R"ASM(
rt_calloc:                          # calloc(n, size): new memory is already 0
	lw   $a0, 0($sp)
	lw   $t0, 4($sp)
	mul  $a0, $a0, $t0
	j    rt_alloc
)ASM"};

const Routine R_REALLOC = {"rt_realloc", {"rt_alloc"}, R"ASM(
rt_realloc:                         # realloc(p, n): new block, old contents copied
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	lw   $a0, 12($sp)
	jal  rt_alloc
	lw   $t0, 8($sp)                # old block
	beqz $t0, rt_realloc_done
	lw   $t1, -4($t0)               # old size
	lw   $t2, 12($sp)               # new size
	ble  $t1, $t2, rt_realloc_copy
	move $t1, $t2
rt_realloc_copy:
	move $t3, $v0
rt_realloc_loop:
	blez $t1, rt_realloc_done
	lbu  $t4, 0($t0)
	sb   $t4, 0($t3)
	addiu $t0, $t0, 1
	addiu $t3, $t3, 1
	addiu $t1, $t1, -1
	j    rt_realloc_loop
rt_realloc_done:
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_FREE = {"rt_free", {}, R"ASM(
rt_free:                            # free(p): nothing to do (the heap only grows)
	jr   $ra
)ASM"};

// ---------------------------------------------------------------------------
// Strings and memory blocks
// ---------------------------------------------------------------------------
const Routine R_STRLEN = {"rt_strlen", {}, R"ASM(
rt_strlen:                          # strlen(s)
	lw   $t0, 0($sp)
	move $v0, $zero
rt_strlen_loop:
	addu $t1, $t0, $v0
	lbu  $t1, 0($t1)
	beqz $t1, rt_strlen_end
	addiu $v0, $v0, 1
	j    rt_strlen_loop
rt_strlen_end:
	jr   $ra
)ASM"};

const Routine R_STRCPY = {"rt_strcpy", {}, R"ASM(
rt_strcpy:                          # strcpy(dst, src)
	lw   $v0, 0($sp)
	lw   $t1, 4($sp)
	move $t0, $v0
rt_strcpy_loop:
	lbu  $t2, 0($t1)
	sb   $t2, 0($t0)
	addiu $t0, $t0, 1
	addiu $t1, $t1, 1
	bnez $t2, rt_strcpy_loop
	jr   $ra
)ASM"};

const Routine R_STRNCPY = {"rt_strncpy", {}, R"ASM(
rt_strncpy:                         # strncpy(dst, src, n): pads with 0
	lw   $v0, 0($sp)
	lw   $t1, 4($sp)
	lw   $t3, 8($sp)
	move $t0, $v0
rt_strncpy_loop:
	blez $t3, rt_strncpy_end
	lbu  $t2, 0($t1)
	sb   $t2, 0($t0)
	addiu $t0, $t0, 1
	addiu $t3, $t3, -1
	beqz $t2, rt_strncpy_loop       # after the end: keep writing zeros
	addiu $t1, $t1, 1
	j    rt_strncpy_loop
rt_strncpy_end:
	jr   $ra
)ASM"};

const Routine R_STRCAT = {"rt_strcat", {}, R"ASM(
rt_strcat:                          # strcat(dst, src)
	lw   $v0, 0($sp)
	lw   $t1, 4($sp)
	move $t0, $v0
rt_strcat_end:
	lbu  $t2, 0($t0)
	beqz $t2, rt_strcat_copy
	addiu $t0, $t0, 1
	j    rt_strcat_end
rt_strcat_copy:
	lbu  $t2, 0($t1)
	sb   $t2, 0($t0)
	addiu $t0, $t0, 1
	addiu $t1, $t1, 1
	bnez $t2, rt_strcat_copy
	jr   $ra
)ASM"};

const Routine R_STRNCAT = {"rt_strncat", {}, R"ASM(
rt_strncat:                         # strncat(dst, src, n)
	lw   $v0, 0($sp)
	lw   $t1, 4($sp)
	lw   $t3, 8($sp)
	move $t0, $v0
rt_strncat_end:
	lbu  $t2, 0($t0)
	beqz $t2, rt_strncat_copy
	addiu $t0, $t0, 1
	j    rt_strncat_end
rt_strncat_copy:
	blez $t3, rt_strncat_done
	lbu  $t2, 0($t1)
	beqz $t2, rt_strncat_done
	sb   $t2, 0($t0)
	addiu $t0, $t0, 1
	addiu $t1, $t1, 1
	addiu $t3, $t3, -1
	j    rt_strncat_copy
rt_strncat_done:
	sb   $zero, 0($t0)
	jr   $ra
)ASM"};

const Routine R_STRCMP = {"rt_strcmp", {}, R"ASM(
rt_strcmp:                          # strcmp(a, b): difference of the first different characters
	lw   $t0, 0($sp)
	lw   $t1, 4($sp)
rt_strcmp_loop:
	lbu  $t2, 0($t0)
	lbu  $t3, 0($t1)
	bne  $t2, $t3, rt_strcmp_diff
	beqz $t2, rt_strcmp_diff
	addiu $t0, $t0, 1
	addiu $t1, $t1, 1
	j    rt_strcmp_loop
rt_strcmp_diff:
	subu $v0, $t2, $t3
	jr   $ra
)ASM"};

const Routine R_STRNCMP = {"rt_strncmp", {}, R"ASM(
rt_strncmp:                         # strncmp(a, b, n)
	lw   $t0, 0($sp)
	lw   $t1, 4($sp)
	lw   $t4, 8($sp)
	move $v0, $zero
rt_strncmp_loop:
	blez $t4, rt_strncmp_end
	lbu  $t2, 0($t0)
	lbu  $t3, 0($t1)
	subu $v0, $t2, $t3
	bnez $v0, rt_strncmp_end
	beqz $t2, rt_strncmp_end
	addiu $t0, $t0, 1
	addiu $t1, $t1, 1
	addiu $t4, $t4, -1
	j    rt_strncmp_loop
rt_strncmp_end:
	jr   $ra
)ASM"};

const Routine R_STRCHR = {"rt_strchr", {}, R"ASM(
rt_strchr:                          # strchr(s, c): address of c in s, or NULL
	lw   $v0, 0($sp)
	lw   $t1, 4($sp)
	andi $t1, $t1, 0xff
rt_strchr_loop:
	lbu  $t2, 0($v0)
	beq  $t2, $t1, rt_strchr_end
	beqz $t2, rt_strchr_none
	addiu $v0, $v0, 1
	j    rt_strchr_loop
rt_strchr_none:
	move $v0, $zero
rt_strchr_end:
	jr   $ra
)ASM"};

const Routine R_STRSTR = {"rt_strstr", {}, R"ASM(
rt_strstr:                          # strstr(text, word): address of word in text, or NULL
	lw   $v0, 0($sp)
	lw   $t1, 4($sp)
rt_strstr_try:
	move $t2, $v0
	move $t3, $t1
rt_strstr_cmp:
	lbu  $t5, 0($t3)
	beqz $t5, rt_strstr_found
	lbu  $t4, 0($t2)
	bne  $t4, $t5, rt_strstr_next
	addiu $t2, $t2, 1
	addiu $t3, $t3, 1
	j    rt_strstr_cmp
rt_strstr_next:
	lbu  $t4, 0($v0)
	beqz $t4, rt_strstr_none
	addiu $v0, $v0, 1
	j    rt_strstr_try
rt_strstr_none:
	move $v0, $zero
rt_strstr_found:
	jr   $ra
)ASM"};

const Routine R_STRREV = {"rt_strrev", {}, R"ASM(
rt_strrev:                          # strrev(s): reverses s in place
	lw   $v0, 0($sp)
	move $t0, $v0
	move $t1, $v0
rt_strrev_end:
	lbu  $t2, 0($t1)
	beqz $t2, rt_strrev_swap
	addiu $t1, $t1, 1
	j    rt_strrev_end
rt_strrev_swap:
	addiu $t1, $t1, -1
rt_strrev_loop:
	bge  $t0, $t1, rt_strrev_done
	lbu  $t2, 0($t0)
	lbu  $t3, 0($t1)
	sb   $t3, 0($t0)
	sb   $t2, 0($t1)
	addiu $t0, $t0, 1
	addiu $t1, $t1, -1
	j    rt_strrev_loop
rt_strrev_done:
	jr   $ra
)ASM"};

const Routine R_MEMSET = {"rt_memset", {}, R"ASM(
rt_memset:                          # memset(p, c, n)
	lw   $v0, 0($sp)
	lw   $t1, 4($sp)
	lw   $t2, 8($sp)
	move $t0, $v0
rt_memset_loop:
	blez $t2, rt_memset_end
	sb   $t1, 0($t0)
	addiu $t0, $t0, 1
	addiu $t2, $t2, -1
	j    rt_memset_loop
rt_memset_end:
	jr   $ra
)ASM"};

const Routine R_MEMCPY = {"rt_memcpy", {}, R"ASM(
rt_memcpy:                          # memcpy(dst, src, n)
	lw   $v0, 0($sp)
	lw   $t1, 4($sp)
	lw   $t2, 8($sp)
	move $t0, $v0
rt_memcpy_loop:
	blez $t2, rt_memcpy_end
	lbu  $t3, 0($t1)
	sb   $t3, 0($t0)
	addiu $t0, $t0, 1
	addiu $t1, $t1, 1
	addiu $t2, $t2, -1
	j    rt_memcpy_loop
rt_memcpy_end:
	jr   $ra
)ASM"};

const Routine R_MEMCMP = {"rt_memcmp", {}, R"ASM(
rt_memcmp:                          # memcmp(a, b, n)
	lw   $t0, 0($sp)
	lw   $t1, 4($sp)
	lw   $t4, 8($sp)
	move $v0, $zero
rt_memcmp_loop:
	blez $t4, rt_memcmp_end
	lbu  $t2, 0($t0)
	lbu  $t3, 0($t1)
	subu $v0, $t2, $t3
	bnez $v0, rt_memcmp_end
	addiu $t0, $t0, 1
	addiu $t1, $t1, 1
	addiu $t4, $t4, -1
	j    rt_memcmp_loop
rt_memcmp_end:
	jr   $ra
)ASM"};

// ---------------------------------------------------------------------------
// Characters and numbers (the is... functions return 0 or 1)
// ---------------------------------------------------------------------------
const Routine R_TOUPPER = {"rt_toupper", {}, R"ASM(
rt_toupper:
	lw   $v0, 0($sp)
	addiu $t0, $v0, -97
	bltz $t0, rt_toupper_end
	slti $t0, $t0, 26
	beqz $t0, rt_toupper_end
	addiu $v0, $v0, -32
rt_toupper_end:
	jr   $ra
)ASM"};

const Routine R_TOLOWER = {"rt_tolower", {}, R"ASM(
rt_tolower:
	lw   $v0, 0($sp)
	addiu $t0, $v0, -65
	bltz $t0, rt_tolower_end
	slti $t0, $t0, 26
	beqz $t0, rt_tolower_end
	addiu $v0, $v0, 32
rt_tolower_end:
	jr   $ra
)ASM"};

const Routine R_ISDIGIT = {"rt_isdigit", {}, R"ASM(
rt_isdigit:
	lw   $t0, 0($sp)
	addiu $t0, $t0, -48
	sltiu $v0, $t0, 10
	jr   $ra
)ASM"};

const Routine R_ISUPPER = {"rt_isupper", {}, R"ASM(
rt_isupper:
	lw   $t0, 0($sp)
	addiu $t0, $t0, -65
	sltiu $v0, $t0, 26
	jr   $ra
)ASM"};

const Routine R_ISLOWER = {"rt_islower", {}, R"ASM(
rt_islower:
	lw   $t0, 0($sp)
	addiu $t0, $t0, -97
	sltiu $v0, $t0, 26
	jr   $ra
)ASM"};

const Routine R_ISALPHA = {"rt_isalpha", {}, R"ASM(
rt_isalpha:
	lw   $t0, 0($sp)
	ori  $t0, $t0, 32               # lower case
	addiu $t0, $t0, -97
	sltiu $v0, $t0, 26
	jr   $ra
)ASM"};

const Routine R_ISALNUM = {"rt_isalnum", {}, R"ASM(
rt_isalnum:
	lw   $t0, 0($sp)
	addiu $t1, $t0, -48
	sltiu $v0, $t1, 10
	bnez $v0, rt_isalnum_end
	ori  $t0, $t0, 32
	addiu $t0, $t0, -97
	sltiu $v0, $t0, 26
rt_isalnum_end:
	jr   $ra
)ASM"};

const Routine R_ISSPACE = {"rt_isspace", {}, R"ASM(
rt_isspace:
	lw   $t0, 0($sp)
	li   $v0, 1
	li   $t1, 32
	beq  $t0, $t1, rt_isspace_end
	addiu $t0, $t0, -9
	sltiu $v0, $t0, 5
rt_isspace_end:
	jr   $ra
)ASM"};

const Routine R_ABS = {"rt_abs", {}, R"ASM(
rt_abs:                             # abs(x)
	lw   $v0, 0($sp)
	bgez $v0, rt_abs_end
	subu $v0, $zero, $v0
rt_abs_end:
	jr   $ra
)ASM"};

const Routine R_ATOI = {"rt_atoi", {}, R"ASM(
rt_atoi:                            # atoi(s)
	lw   $t0, 0($sp)
	move $v0, $zero
	move $t3, $zero
rt_atoi_ws:
	lbu  $t1, 0($t0)
	li   $t2, 32
	beq  $t1, $t2, rt_atoi_skip
	addiu $t2, $t1, -9
	sltiu $t2, $t2, 5
	beqz $t2, rt_atoi_sign
rt_atoi_skip:
	addiu $t0, $t0, 1
	j    rt_atoi_ws
rt_atoi_sign:
	li   $t2, 45
	bne  $t1, $t2, rt_atoi_plus
	li   $t3, 1
	addiu $t0, $t0, 1
	j    rt_atoi_dig
rt_atoi_plus:
	li   $t2, 43
	bne  $t1, $t2, rt_atoi_dig
	addiu $t0, $t0, 1
rt_atoi_dig:
	lbu  $t1, 0($t0)
	addiu $t1, $t1, -48
	sltiu $t2, $t1, 10
	beqz $t2, rt_atoi_end
	mul  $v0, $v0, 10
	addu $v0, $v0, $t1
	addiu $t0, $t0, 1
	j    rt_atoi_dig
rt_atoi_end:
	beqz $t3, rt_atoi_ret
	subu $v0, $zero, $v0
rt_atoi_ret:
	jr   $ra
)ASM"};

const Routine R_ATOF = {"rt_atof", {"rt_read_double", "rt_scan"}, R"ASM(
rt_atof:                            # atof(s)
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	li   $v0, 2
	sw   $v0, rt_in_mode
	lw   $v0, 8($sp)
	sw   $v0, rt_in_ptr
	jal  rt_sc_skipws
	jal  rt_read_double             # $f0 = value (0.0 if there is no number)
	sw   $zero, rt_in_mode
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_EXIT = {"rt_exit", {}, R"ASM(
rt_exit:                            # exit(code)
	lw   $a0, 0($sp)
	li   $v0, 17
	syscall
)ASM"};

const Routine R_RAND = {"rt_rand", {}, R"ASM(
	.data
rt_seed:	.word 1
	.text
rt_rand:                            # rand(): next = next * 1103515245 + 12345, 0 .. 32767
	lw   $t0, rt_seed
	li   $t1, 1103515245
	mul  $t0, $t0, $t1
	addiu $t0, $t0, 12345
	sw   $t0, rt_seed
	srl  $v0, $t0, 16
	andi $v0, $v0, 0x7fff
	jr   $ra
rt_srand:                           # srand(seed)
	lw   $t0, 0($sp)
	sw   $t0, rt_seed
	jr   $ra
)ASM"};

const Routine R_SRAND = {"rt_srand", {"rt_rand"}, ""};

const Routine R_SYSTEM = {"rt_system", {}, R"ASM(
rt_system:                          # system(command): not available in MARS
	li   $v0, -1
	jr   $ra
)ASM"};

// ---------------------------------------------------------------------------
// Math (double arguments and results, in $f0)
// ---------------------------------------------------------------------------
const Routine R_MATHC = {"rt_mathc", {}, R"ASM(
	.data
	.align 3
rt_m_one:	.double 1.0
rt_m_two:	.double 2.0
rt_m_half:	.double 0.5
rt_m_ln2:	.double 0.6931471805599453
rt_m_2pi:	.double 6.283185307179586
rt_m_big:	.double 4503599627370496.0
	.text
)ASM"};

const Routine R_SQRT = {"rt_sqrt", {}, R"ASM(
rt_sqrt:                            # sqrt(x)
	lwc1 $f12, 0($sp)
	lwc1 $f13, 4($sp)
	sqrt.d $f0, $f12
	jr   $ra
)ASM"};

const Routine R_FABS = {"rt_fabs", {}, R"ASM(
rt_fabs:                            # fabs(x)
	lwc1 $f12, 0($sp)
	lwc1 $f13, 4($sp)
	abs.d $f0, $f12
	jr   $ra
)ASM"};

const Routine R_FLOOR = {"rt_floor", {"rt_d2ll", "rt_ll2d", "rt_mathc"}, R"ASM(
# rt_floorceil: $f0 = floor ($a0 = 0) or ceil ($a0 = 1) of $f12
rt_floorceil:
	addiu $sp, $sp, -16
	sw   $ra, 0($sp)
	sw   $a0, 4($sp)
	mov.d $f0, $f12
	abs.d $f2, $f12
	la   $t0, rt_m_big              # |x| >= 2^52: already a whole number
	lwc1 $f4, 0($t0)
	lwc1 $f5, 4($t0)
	c.le.d $f4, $f2
	bc1t rt_fc_done
	mov.d $f6, $f12
	jal  rt_d2ll                    # towards 0
	move $a0, $v0
	move $a1, $v1
	jal  rt_ll2d
	mov.d $f0, $f12
	la   $t0, rt_m_one
	lwc1 $f4, 0($t0)
	lwc1 $f5, 4($t0)
	lw   $a0, 4($sp)
	bnez $a0, rt_fc_ceil
	c.le.d $f0, $f6                 # floor: if result > x, subtract 1
	bc1t rt_fc_done
	sub.d $f0, $f0, $f4
	j    rt_fc_done
rt_fc_ceil:
	c.le.d $f6, $f0                 # ceil: if result < x, add 1
	bc1t rt_fc_done
	add.d $f0, $f0, $f4
rt_fc_done:
	lw   $ra, 0($sp)
	addiu $sp, $sp, 16
	jr   $ra
rt_floor:                           # floor(x)
	lwc1 $f12, 0($sp)
	lwc1 $f13, 4($sp)
	move $a0, $zero
	j    rt_floorceil
)ASM"};

const Routine R_CEIL = {"rt_ceil", {"rt_floor"}, R"ASM(
rt_ceil:                            # ceil(x)
	lwc1 $f12, 0($sp)
	lwc1 $f13, 4($sp)
	li   $a0, 1
	j    rt_floorceil
)ASM"};

const Routine R_EXPC = {"rt_exp_core", {"rt_mathc"}, R"ASM(
# rt_exp_core: $f0 = e^$f12 (x = k*ln2 + r, e^r by its series, times 2^k)
rt_exp_core:
	la   $t0, rt_m_ln2
	lwc1 $f2, 0($t0)
	lwc1 $f3, 4($t0)
	div.d $f4, $f12, $f2
	round.w.d $f4, $f4
	mfc1 $t1, $f4                   # k
	cvt.d.w $f4, $f4
	mul.d $f4, $f4, $f2
	sub.d $f6, $f12, $f4            # r, |r| <= ln2 / 2
	la   $t0, rt_m_one
	lwc1 $f0, 0($t0)                # sum = 1
	lwc1 $f1, 4($t0)
	mov.d $f8, $f0                  # term = 1
	li   $t2, 1
rt_exp_series:
	mul.d $f8, $f8, $f6             # term = term * r / n
	mtc1 $t2, $f10
	cvt.d.w $f10, $f10
	div.d $f8, $f8, $f10
	add.d $f0, $f0, $f8
	addiu $t2, $t2, 1
	slti $t3, $t2, 25
	bnez $t3, rt_exp_series
	la   $t0, rt_m_two
	lwc1 $f2, 0($t0)
	lwc1 $f3, 4($t0)
	la   $t0, rt_m_half
	lwc1 $f4, 0($t0)
	lwc1 $f5, 4($t0)
rt_exp_scale:
	beqz $t1, rt_exp_done
	bltz $t1, rt_exp_neg
	mul.d $f0, $f0, $f2
	addiu $t1, $t1, -1
	j    rt_exp_scale
rt_exp_neg:
	mul.d $f0, $f0, $f4
	addiu $t1, $t1, 1
	j    rt_exp_scale
rt_exp_done:
	jr   $ra
)ASM"};

const Routine R_LOGC = {"rt_log_core", {"rt_mathc"}, R"ASM(
# rt_log_core: $f0 = ln($f12) (x = m * 2^e with m in [1, 2), ln m by the
# series 2 (s + s^3/3 + s^5/5 + ...) with s = (m - 1) / (m + 1))
rt_log_core:
	mtc1 $zero, $f0
	cvt.d.w $f0, $f0
	c.le.d $f12, $f0
	bc1f rt_log_pos
	la   $t0, rt_m_one              # x <= 0: -inf (x = 0) or nan
	lwc1 $f2, 0($t0)
	lwc1 $f3, 4($t0)
	c.eq.d $f12, $f0
	bc1f rt_log_nan
	neg.d $f2, $f2
	div.d $f0, $f2, $f0             # -1 / 0 = -inf
	jr   $ra
rt_log_nan:
	div.d $f0, $f0, $f0             # 0 / 0 = nan
	jr   $ra
rt_log_pos:
	move $t1, $zero                 # e
	mov.d $f6, $f12                 # m
	la   $t0, rt_m_two
	lwc1 $f2, 0($t0)
	lwc1 $f3, 4($t0)
	la   $t0, rt_m_one
	lwc1 $f4, 0($t0)
	lwc1 $f5, 4($t0)
rt_log_down:
	c.lt.d $f6, $f2
	bc1t rt_log_up
	div.d $f6, $f6, $f2
	addiu $t1, $t1, 1
	j    rt_log_down
rt_log_up:
	c.lt.d $f6, $f4
	bc1f rt_log_series
	mul.d $f6, $f6, $f2
	addiu $t1, $t1, -1
	j    rt_log_up
rt_log_series:
	sub.d $f8, $f6, $f4
	add.d $f10, $f6, $f4
	div.d $f8, $f8, $f10            # s
	mul.d $f10, $f8, $f8            # s^2
	mov.d $f0, $f8                  # sum
	mov.d $f14, $f8                 # power of s
	li   $t2, 3
rt_log_loop:
	mul.d $f14, $f14, $f10
	mtc1 $t2, $f16
	cvt.d.w $f16, $f16
	div.d $f16, $f14, $f16
	add.d $f0, $f0, $f16
	addiu $t2, $t2, 2
	slti $t3, $t2, 61
	bnez $t3, rt_log_loop
	add.d $f0, $f0, $f0             # * 2
	la   $t0, rt_m_ln2
	lwc1 $f2, 0($t0)
	lwc1 $f3, 4($t0)
	mtc1 $t1, $f4
	cvt.d.w $f4, $f4
	mul.d $f4, $f4, $f2
	add.d $f0, $f0, $f4             # + e * ln 2
	jr   $ra
)ASM"};

const Routine R_EXP = {"rt_exp", {"rt_exp_core"}, R"ASM(
rt_exp:                             # exp(x)
	lwc1 $f12, 0($sp)
	lwc1 $f13, 4($sp)
	j    rt_exp_core
)ASM"};

const Routine R_LOG = {"rt_log", {"rt_log_core"}, R"ASM(
rt_log:                             # log(x), natural logarithm
	lwc1 $f12, 0($sp)
	lwc1 $f13, 4($sp)
	j    rt_log_core
)ASM"};

const Routine R_POW = {"rt_pow", {"rt_exp_core", "rt_log_core", "rt_mathc"}, R"ASM(
rt_pow:                             # pow(x, y)
	addiu $sp, $sp, -8
	sw   $ra, 0($sp)
	lwc1 $f20, 8($sp)               # x
	lwc1 $f21, 12($sp)
	lwc1 $f22, 16($sp)              # y
	lwc1 $f23, 20($sp)
	round.w.d $f24, $f22            # whole y: multiply (exact, x may be negative)
	mfc1 $t4, $f24
	cvt.d.w $f24, $f24
	c.eq.d $f24, $f22
	bc1f rt_pow_real
	la   $t0, rt_m_one
	lwc1 $f0, 0($t0)
	lwc1 $f1, 4($t0)
	move $t5, $t4
	bgez $t5, rt_pow_loop
	subu $t5, $zero, $t5
rt_pow_loop:
	beqz $t5, rt_pow_sign
	andi $t6, $t5, 1
	beqz $t6, rt_pow_sq
	mul.d $f0, $f0, $f20
rt_pow_sq:
	mul.d $f20, $f20, $f20
	srl  $t5, $t5, 1
	j    rt_pow_loop
rt_pow_sign:
	bgez $t4, rt_pow_done
	lwc1 $f2, 0($t0)                # negative power: 1 / result
	lwc1 $f3, 4($t0)
	div.d $f0, $f2, $f0
	j    rt_pow_done
rt_pow_real:
	mov.d $f12, $f20                # e^(y * ln x)
	jal  rt_log_core
	mul.d $f12, $f0, $f22
	jal  rt_exp_core
rt_pow_done:
	lw   $ra, 0($sp)
	addiu $sp, $sp, 8
	jr   $ra
)ASM"};

const Routine R_SINCOS = {"rt_sincos", {"rt_mathc"}, R"ASM(
# rt_sincos: $f0 = sin($f12) ($a0 = 0) or cos($f12) ($a0 = 1), by the Taylor
# series after reducing x into [-pi, pi]
rt_sincos:
	la   $t0, rt_m_2pi
	lwc1 $f2, 0($t0)
	lwc1 $f3, 4($t0)
	div.d $f4, $f12, $f2
	round.w.d $f4, $f4
	cvt.d.w $f4, $f4
	mul.d $f4, $f4, $f2
	sub.d $f6, $f12, $f4            # r
	mul.d $f8, $f6, $f6             # r^2
	la   $t0, rt_m_one
	lwc1 $f10, 0($t0)
	lwc1 $f11, 4($t0)
	li   $t1, 1                     # sin: term = r, n = 1
	mov.d $f14, $f6
	beqz $a0, rt_sc_start
	li   $t1, 0                     # cos: term = 1, n = 0
	mov.d $f14, $f10
rt_sc_start:
	mov.d $f0, $f14
	li   $t2, 0
rt_sc_term:
	neg.d $f14, $f14                # term = -term * r^2 / ((n+1)(n+2))
	mul.d $f14, $f14, $f8
	addiu $t3, $t1, 1
	addiu $t4, $t1, 2
	mul  $t3, $t3, $t4
	mtc1 $t3, $f16
	cvt.d.w $f16, $f16
	div.d $f14, $f14, $f16
	add.d $f0, $f0, $f14
	addiu $t1, $t1, 2
	addiu $t2, $t2, 1
	slti $t3, $t2, 22
	bnez $t3, rt_sc_term
	jr   $ra
)ASM"};

const Routine R_SIN = {"rt_sin", {"rt_sincos"}, R"ASM(
rt_sin:                             # sin(x)
	lwc1 $f12, 0($sp)
	lwc1 $f13, 4($sp)
	move $a0, $zero
	j    rt_sincos
)ASM"};

const Routine R_COS = {"rt_cos", {"rt_sincos"}, R"ASM(
rt_cos:                             # cos(x)
	lwc1 $f12, 0($sp)
	lwc1 $f13, 4($sp)
	li   $a0, 1
	j    rt_sincos
)ASM"};

const vector<const Routine*>& allRoutines() {
    static const vector<const Routine*> all = {
        &R_LLMUL, &R_UDIVMOD, &R_ULLDIV, &R_ULLMOD, &R_LLDIVMOD, &R_LLDIV, &R_LLMOD,
        &R_LLSHL, &R_LLSHR, &R_ULLSHR, &R_LLCMP, &R_ULLCMP, &R_TWO32, &R_LL2D, &R_ULL2D,
        &R_D2ULL, &R_D2LL, &R_PUTC, &R_FORMAT, &R_PRINTF, &R_SPRINTF, &R_PUTS,
        &R_PUTCHAR, &R_GETC, &R_READDOUBLE, &R_SCAN, &R_SCANF, &R_SSCANF,
        &R_GETCHAR, &R_GETS,
        &R_ALLOC, &R_MALLOC, &R_CALLOC, &R_REALLOC, &R_FREE, &R_STRLEN, &R_STRCPY,
        &R_STRNCPY, &R_STRCAT, &R_STRNCAT, &R_STRCMP, &R_STRNCMP, &R_STRCHR, &R_STRSTR,
        &R_STRREV, &R_MEMSET, &R_MEMCPY, &R_MEMCMP, &R_TOUPPER, &R_TOLOWER, &R_ISDIGIT,
        &R_ISUPPER, &R_ISLOWER, &R_ISALPHA, &R_ISALNUM, &R_ISSPACE, &R_ABS, &R_ATOI, &R_ATOF,
        &R_EXIT, &R_RAND, &R_SRAND, &R_SYSTEM, &R_MATHC, &R_SQRT, &R_FABS, &R_FLOOR, &R_CEIL,
        &R_EXPC, &R_LOGC, &R_EXP, &R_LOG, &R_POW, &R_SINCOS, &R_SIN, &R_COS};
    return all;
}

} // namespace

// Copies the routines the program uses, and the ones they need, in the
// order of the table above.
void emitRuntime(std::ostream& o) {
    std::map<string, const Routine*> byName;
    for (auto* r : allRoutines()) byName[r->name] = r;
    std::set<string> needed;
    vector<string> work(runtimeUsed.begin(), runtimeUsed.end());
    while (!work.empty()) {
        string n = work.back();
        work.pop_back();
        if (needed.count(n)) continue;
        if (!byName.count(n)) { errors.push_back("no run-time routine " + n); continue; }
        needed.insert(n);
        for (auto& d : byName[n]->needs) work.push_back(d);
    }
    if (needed.empty()) return;
    o << "\n# ================================================================\n";
    o << "# Run-time library (only the routines this program uses)\n";
    o << "# ================================================================\n";
    for (auto* r : allRoutines())
        if (needed.count(r->name)) o << r->code;
}

} // namespace mips
