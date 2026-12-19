.section .text, "ax", @progbits
.align 4
.word 0x36b1c5a6
.global init_module
.type init_module, @function
init_module:
    b haotian_oc_init
.size init_module, .-init_module

.align 4
.word 0xa540670c
.global cleanup_module
.type cleanup_module, @function
cleanup_module:
    b haotian_oc_exit
.size cleanup_module, .-cleanup_module

.align 4
.word 0x358cfb77
.global haotian_phy_enable_tramp
.type haotian_phy_enable_tramp, @function
haotian_phy_enable_tramp:
    b haotian_phy_enable_hook
.size haotian_phy_enable_tramp, .-haotian_phy_enable_tramp

.align 4
.word 0x3dd9e28b
.global haotian_phy_commit_tramp
.type haotian_phy_commit_tramp, @function
haotian_phy_commit_tramp:
    b haotian_phy_commit_hook
.size haotian_phy_commit_tramp, .-haotian_phy_commit_tramp

.section .plt, "ax", @progbits
.align 4
.byte 0

.section .init.plt, "ax", @progbits
.byte 0

/* Reserve 0x800 bytes so haotian_ko_patcher can shrink/adjust sh_size, name offset,
 * and init/exit relocation offsets to match any Xiaomi 15 Pro (haotian) kernel's struct module. */
.section .gnu.linkonce.this_module, "aw", @progbits
.align 6
.global __this_module
__this_module:
    .fill 0x18, 1, 0
    .asciz "haotian_disp_oc"
    .fill (0x188 - 0x18 - 16), 1, 0
    .quad init_module
    .fill (0x5b8 - 0x190), 1, 0
    .quad cleanup_module
    .fill (0x800 - 0x5c0), 1, 0

.section .modinfo, "a", @progbits
    .asciz "license=GPL"
    .asciz "author=GitHub:MoChara"
    .asciz "description=Xiaomi 15 Pro (haotian) 144/165/185Hz Display OC KO Module"
    .asciz "name=haotian_disp_oc"
    .asciz "intree=Y"
/* Keep vermagic= last in .modinfo with a 256-byte NUL-padded slot for in-place patching */
.Lvermagic_start:
    .asciz "vermagic=6.6.118-android15-8-gb9cc6ec16bc8-abogki536571621-4k SMP preempt mod_unload modversions aarch64"
    .fill (256 - (. - .Lvermagic_start)), 1, 0

.section __versions, "a", @progbits
.align 3

.quad 0x4e276f37
.ascii "module_layout\0"
.fill (56 - 14), 1, 0

.quad 0x92997ed8
.ascii "_printk\0"
.fill (56 - 8), 1, 0

.quad 0x0472cf3b
.ascii "register_kprobe\0"
.fill (56 - 16), 1, 0

.quad 0xeb78b1ed
.ascii "unregister_kprobe\0"
.fill (56 - 18), 1, 0

.quad 0xd5977bfb
.ascii "mutex_lock\0"
.fill (56 - 11), 1, 0

.quad 0xed55cabd
.ascii "mutex_unlock\0"
.fill (56 - 13), 1, 0

.quad 0xeb233a45
.ascii "__kmalloc\0"
.fill (56 - 10), 1, 0

.quad 0x66b4cc41
.ascii "kmemdup\0"
.fill (56 - 8), 1, 0

.quad 0x4829a47e
.ascii "memcpy\0"
.fill (56 - 7), 1, 0
