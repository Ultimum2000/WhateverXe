// Gen12 (Tiger Lake) source of TGL VA driver VP kernel entry 4, kern_tgl_vp_fix.hpp gen12Entry4.
// From IGA's Gen11 disassembly of the donor entry (iga64 -p 11 -d -Xprint-hex-floats, IGC v2.44.5):
// the instructions are unchanged except the five sends, mapped as the companion maps entry 3
// (send 0xC -> send.dc1 ... null 0x0; sends exdesc 0x10C/0x8C -> send.dc1 src0 src1 0x100/0x80;
// spawner EOT -> send.ts {EOT}). Regenerate the 1928 bytes with:
//   iga64 -p XE -a -Xauto-deps -Xautocompact tgl_vp_entry4_xe.asm -o entry4.bin
// then zero-pad to the entry's 2032 bytes.
(W)     mov (8|M0)               r113.0<1>:f   r0.0<8;8,1>:f
(W)     mov (1|M0)               r113.2<1>:f   0x7000F:f
(W)     mov (1|M0)               r113.0<1>:f   r1.0<0;1,0>:f
        math.iqot (1|M0)         r12.2<1>:d    r1.1<0;1,0>:d     2:d
(W)     mov (1|M0)               r113.1<1>:f   r1.1<0;1,0>:f
        shr (4|M0)               r12.3<1>:ud   r1.2<4;4,1>:ud    0x10:uw
(W) send.dc1 (8|M0) r37 r113 null 0x0 0x02490000
(W)     mov (1|M0)               r113.2<1>:f   0x3000F:f
(W)     mov (1|M0)               r12.14<1>:hf  0x1:hf
(W)     mov (1|M0)               r113.1<1>:f   r12.2<0;1,0>:f
(W)     mov (1|M0)               f0.0<1>:ud    r12.3<0;1,0>:ud
(W) send.dc1 (8|M0) r41 r113 null 0x0 0x02290001
        and (1|M0)               r1.6<1>:d     r1.2<0;1,0>:d     0xFFFF:uw
(f0.0)  sel (32|M0)              r2.0<1>:w     r12.14<0;1,0>:w   0:w
(W)     mov (1|M0)               f0.0<1>:ud    r1.6<0;1,0>:ud
        and (1|M0)               r1.7<1>:d     r1.3<0;1,0>:d     0xFFFF:uw
(f0.0)  sel (32|M0)              r4.0<1>:w     r12.14<0;1,0>:w   0:w
(W)     mov (1|M0)               f0.0<1>:ud    r12.4<0;1,0>:ud
        and (1|M0)               r12.0<1>:d    r1.4<0;1,0>:d     0xFFFF:uw
(f0.0)  sel (32|M0)              r6.0<1>:w     r12.14<0;1,0>:w   0:w
(W)     mov (1|M0)               f0.0<1>:ud    r1.7<0;1,0>:ud
        and (1|M0)               r12.1<1>:d    r1.5<0;1,0>:d     0xFFFF:uw
(f0.0)  sel (32|M0)              r8.0<1>:w     r12.14<0;1,0>:w   0:w
(W)     mov (1|M0)               f0.0<1>:ud    r12.5<0;1,0>:ud
(W)     mov (1|M0)               r113.2<1>:f   0x7000F:f
(f0.0)  sel (32|M0)              r10.0<1>:w    r12.14<0;1,0>:w   0:w
(W)     mov (1|M0)               f0.0<1>:ud    r12.0<0;1,0>:ud
(W)     mov (1|M0)               r113.1<1>:f   r1.1<0;1,0>:f
(f0.0)  sel (32|M0)              r13.0<1>:w    r12.14<0;1,0>:w   0:w
(W)     mov (1|M0)               f0.0<1>:ud    r12.6<0;1,0>:ud
(W)     mov (8|M0)               r127.0<1>:f   r0.0<8;8,1>:f
(f0.0)  sel (32|M0)              r15.0<1>:w    r12.14<0;1,0>:w   0:w
(W)     mov (1|M0)               f0.0<1>:ud    r12.1<0;1,0>:ud
(f0.0)  sel (32|M0)              r17.0<1>:w    r12.14<0;1,0>:w   0:w
        cmp (16|M0)   (ne)f0.0   null<1>:w     r2.0<16;16,1>:w   0:w
(f0.0)  sel (16|M0)              r19.0<1>:d    r12.14<0;1,0>:w   0:w
        cmp (16|M0)   (ne)f0.0   null<1>:w     r4.0<16;16,1>:w   0:w
(f0.0)  sel (16|M0)              r23.0<1>:d    r12.14<0;1,0>:w   0:w
        cmp (16|M0)   (ne)f0.0   null<1>:w     r6.0<16;16,1>:w   0:w
(f0.0)  sel (16|M0)              r25.0<1>:d    r12.14<0;1,0>:w   0:w
        cmp (16|M0)   (ne)f0.0   null<1>:w     r8.0<16;16,1>:w   0:w
(f0.0)  sel (16|M0)              r27.0<1>:d    r12.14<0;1,0>:w   0:w
        cmp (16|M0)   (ne)f0.0   null<1>:w     r10.0<16;16,1>:w  0:w
(f0.0)  sel (16|M0)              r29.0<1>:d    r12.14<0;1,0>:w   0:w
        cmp (16|M0)   (ne)f0.0   null<1>:w     r13.0<16;16,1>:w  0:w
(f0.0)  sel (16|M0)              r31.0<1>:d    r12.14<0;1,0>:w   0:w
        cmp (16|M0)   (ne)f0.0   null<1>:w     r15.0<16;16,1>:w  0:w
(f0.0)  sel (16|M0)              r33.0<1>:d    r12.14<0;1,0>:w   0:w
        cmp (16|M0)   (ne)f0.0   null<1>:w     r17.0<16;16,1>:w  0:w
        add (16|M0)              r21.0<1>:d    r19.0<8;8,1>:d    -r23.0<8;8,1>:d
        add (16|M0)              r23.0<1>:d    r23.0<8;8,1>:d    -r25.0<8;8,1>:d
(f0.0)  sel (16|M0)              r35.0<1>:d    r12.14<0;1,0>:w   0:w
        add (16|M0)              r25.0<1>:d    r25.0<8;8,1>:d    -r27.0<8;8,1>:d
        add (16|M0)              r27.0<1>:d    r27.0<8;8,1>:d    -r29.0<8;8,1>:d
        add (16|M0)              r29.0<1>:d    r29.0<8;8,1>:d    -r31.0<8;8,1>:d
        add (16|M0)              r31.0<1>:d    r31.0<8;8,1>:d    -r33.0<8;8,1>:d
        add (16|M0)              r33.0<1>:d    r33.0<8;8,1>:d    -r35.0<8;8,1>:d
        add (16|M0)              r35.0<1>:d    r35.0<8;8,1>:d    -r19.0<8;8,1>:d
        mov (16|M0)              r59.0<1>:f    r21.0<8;8,1>:d
        mov (16|M0)              r61.0<1>:f    r23.0<8;8,1>:d
        mov (16|M0)              r63.0<1>:f    r25.0<8;8,1>:d
        mov (16|M0)              r65.0<1>:f    r27.0<8;8,1>:d
        mov (16|M0)              r67.0<1>:f    r29.0<8;8,1>:d
        mov (16|M0)              r69.0<1>:f    r31.0<8;8,1>:d
        mov (16|M0)              r71.0<1>:f    r33.0<8;8,1>:d
        mov (16|M0)              r73.0<1>:f    r35.0<8;8,1>:d
        mov (16|M0)              r43.0<1>:f    r37.0<8;8,1>:ub
        mov (16|M0)              r45.0<1>:f    r37.16<8;8,1>:ub
        mov (16|M0)              r47.0<1>:f    r38.0<8;8,1>:ub
        mov (16|M0)              r49.0<1>:f    r38.16<8;8,1>:ub
        mov (16|M0)              r51.0<1>:f    r39.0<8;8,1>:ub
        mov (16|M0)              r53.0<1>:f    r39.16<8;8,1>:ub
        mov (16|M0)              r55.0<1>:f    r40.0<8;8,1>:ub
        mov (16|M0)              r57.0<1>:f    r40.16<8;8,1>:ub
        mul (16|M0)              r59.0<1>:f    r59.0<8;8,1>:f    0x3EDBDBDC:f
        mul (16|M0)              r61.0<1>:f    r61.0<8;8,1>:f    0x3EDBDBDC:f
        mul (16|M0)              r63.0<1>:f    r63.0<8;8,1>:f    0x3EDBDBDC:f
        mul (16|M0)              r65.0<1>:f    r65.0<8;8,1>:f    0x3EDBDBDC:f
        mul (16|M0)              r67.0<1>:f    r67.0<8;8,1>:f    0x3EDBDBDC:f
        mul (16|M0)              r69.0<1>:f    r69.0<8;8,1>:f    0x3EDBDBDC:f
        mul (16|M0)              r71.0<1>:f    r71.0<8;8,1>:f    0x3EDBDBDC:f
        mul (16|M0)              r73.0<1>:f    r73.0<8;8,1>:f    0x3EDBDBDC:f
        add (16|M0)              r59.0<1>:f    r59.0<8;8,1>:f    r43.0<8;8,1>:f
        add (16|M0)              r61.0<1>:f    r61.0<8;8,1>:f    r45.0<8;8,1>:f
        add (16|M0)              r63.0<1>:f    r63.0<8;8,1>:f    r47.0<8;8,1>:f
        add (16|M0)              r65.0<1>:f    r65.0<8;8,1>:f    r49.0<8;8,1>:f
        add (16|M0)              r67.0<1>:f    r67.0<8;8,1>:f    r51.0<8;8,1>:f
        add (16|M0)              r69.0<1>:f    r69.0<8;8,1>:f    r53.0<8;8,1>:f
        add (16|M0)              r71.0<1>:f    r71.0<8;8,1>:f    r55.0<8;8,1>:f
        add (16|M0)              r73.0<1>:f    r73.0<8;8,1>:f    r57.0<8;8,1>:f
        mov (16|M0)              r95.0<1>:f    r41.0<8;8,1>:ub
        mov (16|M0)              r97.0<1>:f    r41.16<8;8,1>:ub
        mov (16|M0)              r99.0<1>:f    r42.0<8;8,1>:ub
        mov (16|M0)              r101.0<1>:f   r42.16<8;8,1>:ub
        mul (16|M0)              r59.0<1>:f    r59.0<8;8,1>:f    0x3F5BDBDC:f
        mul (16|M0)              r61.0<1>:f    r61.0<8;8,1>:f    0x3F5BDBDC:f
        mul (16|M0)              r63.0<1>:f    r63.0<8;8,1>:f    0x3F5BDBDC:f
        mul (16|M0)              r65.0<1>:f    r65.0<8;8,1>:f    0x3F5BDBDC:f
        mul (16|M0)              r67.0<1>:f    r67.0<8;8,1>:f    0x3F5BDBDC:f
        mul (16|M0)              r69.0<1>:f    r69.0<8;8,1>:f    0x3F5BDBDC:f
        mul (16|M0)              r71.0<1>:f    r71.0<8;8,1>:f    0x3F5BDBDC:f
        mul (16|M0)              r73.0<1>:f    r73.0<8;8,1>:f    0x3F5BDBDC:f
        mul (16|M0)              r95.0<1>:f    r95.0<8;8,1>:f    0x3F60E0E1:f
        mul (16|M0)              r97.0<1>:f    r97.0<8;8,1>:f    0x3F60E0E1:f
        mul (16|M0)              r99.0<1>:f    r99.0<8;8,1>:f    0x3F60E0E1:f
        mul (16|M0)              r101.0<1>:f   r101.0<8;8,1>:f   0x3F60E0E1:f
        rnde (16|M0)             r59.0<1>:f    r59.0<8;8,1>:f
        rnde (16|M0)             r61.0<1>:f    r61.0<8;8,1>:f
        rnde (16|M0)             r63.0<1>:f    r63.0<8;8,1>:f
        rnde (16|M0)             r65.0<1>:f    r65.0<8;8,1>:f
        rnde (16|M0)             r67.0<1>:f    r67.0<8;8,1>:f
        rnde (16|M0)             r69.0<1>:f    r69.0<8;8,1>:f
        rnde (16|M0)             r71.0<1>:f    r71.0<8;8,1>:f
        rnde (16|M0)             r73.0<1>:f    r73.0<8;8,1>:f
        rnde (16|M0)             r95.0<1>:f    r95.0<8;8,1>:f
        rnde (16|M0)             r97.0<1>:f    r97.0<8;8,1>:f
        rnde (16|M0)             r99.0<1>:f    r99.0<8;8,1>:f
        rnde (16|M0)             r101.0<1>:f   r101.0<8;8,1>:f
        add (16|M0)              r59.0<1>:f    r59.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r61.0<1>:f    r61.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r63.0<1>:f    r63.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r65.0<1>:f    r65.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r67.0<1>:f    r67.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r69.0<1>:f    r69.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r71.0<1>:f    r71.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r73.0<1>:f    r73.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r95.0<1>:f    r95.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r97.0<1>:f    r97.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r99.0<1>:f    r99.0<8;8,1>:f    0x41800000:f
        add (16|M0)              r101.0<1>:f   r101.0<8;8,1>:f   0x41800000:f
        mov (16|M0)              r75.0<1>:d    r59.0<8;8,1>:f
        mov (16|M0)              r77.0<1>:d    r61.0<8;8,1>:f
        mov (16|M0)              r79.0<1>:d    r63.0<8;8,1>:f
        mov (16|M0)              r81.0<1>:d    r65.0<8;8,1>:f
        mov (16|M0)              r83.0<1>:d    r67.0<8;8,1>:f
        mov (16|M0)              r85.0<1>:d    r69.0<8;8,1>:f
        mov (16|M0)              r87.0<1>:d    r71.0<8;8,1>:f
        mov (16|M0)              r89.0<1>:d    r73.0<8;8,1>:f
        mov (16|M0)              r103.0<1>:d   r95.0<8;8,1>:f
        mov (16|M0)              r105.0<1>:d   r97.0<8;8,1>:f
        mov (16|M0)              r107.0<1>:d   r99.0<8;8,1>:f
        mov (16|M0)              r109.0<1>:d   r101.0<8;8,1>:f
        mov (16|M0)              r91.0<1>:ub   r75.0<4;1,0>:ub
        mov (16|M0)              r92.0<1>:ub   r79.0<4;1,0>:ub
        mov (16|M0)              r91.16<1>:ub  r77.0<4;1,0>:ub
        mov (16|M0)              r92.16<1>:ub  r81.0<4;1,0>:ub
        mov (16|M0)              r93.0<1>:ub   r83.0<4;1,0>:ub
        mov (16|M0)              r94.0<1>:ub   r87.0<4;1,0>:ub
        mov (16|M0)              r93.16<1>:ub  r85.0<4;1,0>:ub
        mov (16|M0)              r94.16<1>:ub  r89.0<4;1,0>:ub
(W) send.dc1 (8|M0) null r113 r91 0x100 0x020A8002
        mov (16|M0)              r111.0<1>:ub  r103.0<4;1,0>:ub
        mov (16|M0)              r112.0<1>:ub  r107.0<4;1,0>:ub
        mov (16|M0)              r111.16<1>:ub  r105.0<4;1,0>:ub
        mov (16|M0)              r112.16<1>:ub  r109.0<4;1,0>:ub
(W)     mov (1|M0)               r113.2<1>:f   0x3000F:f
(W)     mov (1|M0)               r113.1<1>:f   r12.2<0;1,0>:f
(W) send.dc1 (8|M0) null r113 r111 0x80 0x020A8003
(W) send.ts (8|M0) null r127 null 0x0 0x02000010 {EOT}
