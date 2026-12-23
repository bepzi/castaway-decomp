#ifndef PS2_EESTRUCT_H
#define PS2_EESTRUCT_H

/* Register numbers of the Graphics Synthesizer, for A+D data. */
#define SCE_GS_PRIM 0x00
#define SCE_GS_RGBAQ 0x01
#define SCE_GS_ST 0x02
#define SCE_GS_UV 0x03
#define SCE_GS_XYZF2 0x04
#define SCE_GS_XYZ2 0x05
#define SCE_GS_TEX0_1 0x06
#define SCE_GS_CLAMP_1 0x08
#define SCE_GS_XYZ3 0x0d
#define SCE_GIF_PACKED_AD 0x0e
#define SCE_GS_TEX1_1 0x14
#define SCE_GS_XYOFFSET_1 0x18
#define SCE_GS_PRMODECONT 0x1a
#define SCE_GS_MIPTBP1_1 0x34
#define SCE_GS_MIPTBP2_1 0x36
#define SCE_GS_TEXA 0x3b
#define SCE_GS_TEXFLUSH 0x3f
#define SCE_GS_SCISSOR_1 0x40
#define SCE_GS_ALPHA_1 0x42
#define SCE_GS_DIMX 0x44
#define SCE_GS_DTHE 0x45
#define SCE_GS_COLCLAMP 0x46
#define SCE_GS_TEST_1 0x47
#define SCE_GS_PABE 0x49
#define SCE_GS_FBA_1 0x4a
#define SCE_GS_FRAME_1 0x4c
#define SCE_GS_ZBUF_1 0x4e
#define SCE_GS_BITBLTBUF 0x50
#define SCE_GS_TRXPOS 0x51
#define SCE_GS_TRXREG 0x52
#define SCE_GS_TRXDIR 0x53
#define SCE_GS_LABEL 0x62

#define SCE_GS_PRIM_TRISTRIP 4
#define SCE_GS_PRIM_SPRITE 6

#define SCE_GS_SET_PRIM(prim, iip, tme, fge, abe, aa1, fst, ctxt, fix)                                                 \
    ((uint64_t)(prim) | ((uint64_t)(iip) << 3) | ((uint64_t)(tme) << 4) | ((uint64_t)(fge) << 5) |                     \
     ((uint64_t)(abe) << 6) | ((uint64_t)(aa1) << 7) | ((uint64_t)(fst) << 8) | ((uint64_t)(ctxt) << 9) |              \
     ((uint64_t)(fix) << 10))

#define SCE_GS_SET_TEX1(lcm, mxl, mmag, mmin, mtba, l, k)                                                              \
    ((uint64_t)(lcm) | ((uint64_t)(mxl) << 2) | ((uint64_t)(mmag) << 5) | ((uint64_t)(mmin) << 6) |                    \
     ((uint64_t)(mtba) << 9) | ((uint64_t)(l) << 19) | ((uint64_t)(k) << 32))
#define SCE_GS_LINEAR 1
#define SCE_GS_LINEAR_MIPMAP_LINEAR 5

#define SCE_GS_SET_CLAMP(wms, wmt, minu, maxu, minv, maxv)                                                             \
    ((uint64_t)(wms) | ((uint64_t)(wmt) << 2) | ((uint64_t)(minu) << 4) | ((uint64_t)(maxu) << 14) |                   \
     ((uint64_t)(minv) << 24) | ((uint64_t)(maxv) << 34))
#define SCE_GS_CLAMP 1

#define SCE_GS_SET_TEXA(ta0, aem, ta1) ((uint64_t)(ta0) | ((uint64_t)(aem) << 15) | ((uint64_t)(ta1) << 32))

#define SCE_GS_SET_DIMX(dm00, dm01, dm02, dm03, dm10, dm11, dm12, dm13, dm20, dm21, dm22, dm23, dm30, dm31, dm32, dm33) \
    ((uint64_t)(dm00) | ((uint64_t)(dm01) << 4) | ((uint64_t)(dm02) << 8) | ((uint64_t)(dm03) << 12) |                 \
     ((uint64_t)(dm10) << 16) | ((uint64_t)(dm11) << 20) | ((uint64_t)(dm12) << 24) | ((uint64_t)(dm13) << 28) |       \
     ((uint64_t)(dm20) << 32) | ((uint64_t)(dm21) << 36) | ((uint64_t)(dm22) << 40) | ((uint64_t)(dm23) << 44) |       \
     ((uint64_t)(dm30) << 48) | ((uint64_t)(dm31) << 52) | ((uint64_t)(dm32) << 56) | ((uint64_t)(dm33) << 60))

#define SCE_GS_SET_FRAME(fbp, fbw, psm, fbmask)                                                                        \
    ((uint64_t)(fbp) | ((uint64_t)(fbw) << 16) | ((uint64_t)(psm) << 24) | ((uint64_t)(fbmask) << 32))

#define SCE_GS_SET_ZBUF(zbp, psm, zmsk) ((uint64_t)(zbp) | ((uint64_t)(psm) << 24) | ((uint64_t)(zmsk) << 32))

#define SCE_GS_SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld)                                     \
    ((uint64_t)(tbp) | ((uint64_t)(tbw) << 14) | ((uint64_t)(psm) << 20) | ((uint64_t)(tw) << 26) |                    \
     ((uint64_t)(th) << 30) | ((uint64_t)(tcc) << 34) | ((uint64_t)(tfx) << 35) | ((uint64_t)(cbp) << 37) |            \
     ((uint64_t)(cpsm) << 51) | ((uint64_t)(csm) << 55) | ((uint64_t)(csa) << 56) | ((uint64_t)(cld) << 61))

#define SCE_GS_SET_SCISSOR(scax0, scax1, scay0, scay1)                                                                 \
    ((uint64_t)(scax0) | ((uint64_t)(scax1) << 16) | ((uint64_t)(scay0) << 32) | ((uint64_t)(scay1) << 48))

#define SCE_GS_SET_RGBAQ(r, g, b, a, q)                                                                                \
    ((uint64_t)(r) | ((uint64_t)(g) << 8) | ((uint64_t)(b) << 16) | ((uint64_t)(a) << 24) | ((uint64_t)(q) << 32))

#define SCE_GS_SET_ST(s, t) ((uint64_t)(s) | ((uint64_t)(t) << 32))

#define SCE_GS_SET_UV(u, v) ((uint64_t)(u) | ((uint64_t)(v) << 16))

#define SCE_GS_MODULATE 0
#define SCE_GS_DECAL 1

#define SCE_GS_SET_MIPTBP1(tbp1, tbw1, tbp2, tbw2, tbp3, tbw3)                                                          \
    ((uint64_t)(tbp1) | ((uint64_t)(tbw1) << 14) | ((uint64_t)(tbp2) << 20) | ((uint64_t)(tbw2) << 34) |                \
     ((uint64_t)(tbp3) << 40) | ((uint64_t)(tbw3) << 54))

#define SCE_GS_SET_MIPTBP2(tbp4, tbw4, tbp5, tbw5, tbp6, tbw6)                                                          \
    ((uint64_t)(tbp4) | ((uint64_t)(tbw4) << 14) | ((uint64_t)(tbp5) << 20) | ((uint64_t)(tbw5) << 34) |                \
     ((uint64_t)(tbp6) << 40) | ((uint64_t)(tbw6) << 54))

#define SCE_GS_PSMCT32 0
#define SCE_GS_PSMCT24 1
#define SCE_GS_PSMCT16 2
#define SCE_GS_PSMCT16S 10
#define SCE_GS_PSMT8 19
#define SCE_GS_PSMT4 20
#define SCE_GS_PSMT8H 27
#define SCE_GS_PSMZ32 48
#define SCE_GS_PSMZ24 49
#define SCE_GS_PSMZ16 50
#define SCE_GS_PSMZ16S 58

#define SCE_GS_SET_ALPHA(a, b, c, d, fix)                                                                              \
    ((uint64_t)(a) | ((uint64_t)(b) << 2) | ((uint64_t)(c) << 4) | ((uint64_t)(d) << 6) | ((uint64_t)(fix) << 32))

#define SCE_GS_ALPHA_CS 0
#define SCE_GS_ALPHA_CD 1
#define SCE_GS_ALPHA_ZERO 2
#define SCE_GS_ALPHA_AS 0
#define SCE_GS_ALPHA_FIX 2

#define SCE_GS_SET_TEST(ate, atst, aref, afail, date, datm, zte, ztst)                                                 \
    ((uint64_t)(ate) | ((uint64_t)(atst) << 1) | ((uint64_t)(aref) << 4) | ((uint64_t)(afail) << 12) |                 \
     ((uint64_t)(date) << 14) | ((uint64_t)(datm) << 15) | ((uint64_t)(zte) << 16) | ((uint64_t)(ztst) << 17))

#define SCE_GS_ALPHA_ALWAYS 1
#define SCE_GS_ALPHA_GEQUAL 5
#define SCE_GS_DEPTH_ALWAYS 1
#define SCE_GS_DEPTH_GEQUAL 2
#define SCE_GS_DEPTH_GREATER 3

#define SCE_GS_SET_XYOFFSET(ofx, ofy) ((uint64_t)(ofx) | ((uint64_t)(ofy) << 32))

#define SCE_GS_SET_XYZ(x, y, z) ((uint64_t)(x) | ((uint64_t)(y) << 16) | ((uint64_t)(z) << 32))

#define SCE_GS_SET_BITBLTBUF(sbp, sbw, spsm, dbp, dbw, dpsm)                                                           \
    ((uint64_t)(sbp) | ((uint64_t)(sbw) << 16) | ((uint64_t)(spsm) << 24) | ((uint64_t)(dbp) << 32) |                  \
     ((uint64_t)(dbw) << 48) | ((uint64_t)(dpsm) << 56))

#define SCE_GS_SET_TRXPOS(ssax, ssay, dsax, dsay, dir)                                                                 \
    ((uint64_t)(ssax) | ((uint64_t)(ssay) << 16) | ((uint64_t)(dsax) << 32) | ((uint64_t)(dsay) << 48) |               \
     ((uint64_t)(dir) << 59))

#define SCE_GS_SET_TRXREG(rrw, rrh) ((uint64_t)(rrw) | ((uint64_t)(rrh) << 32))
#define SCE_GS_SET_TRXDIR(xdr) ((uint64_t)(xdr))

#define SCE_GIF_PACKED 0
#define SCE_GIF_IMAGE 2
#define SCE_GIF_SET_TAG(nloop, eop, pre, prim, flg, nreg)                                                              \
    ((uint64_t)(nloop) | ((uint64_t)(eop) << 15) | ((uint64_t)(pre) << 46) | ((uint64_t)(prim) << 47) |                \
     ((uint64_t)(flg) << 58) | ((uint64_t)(nreg) << 60))

#endif
