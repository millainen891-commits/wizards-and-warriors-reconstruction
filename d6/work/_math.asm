.386
.387
.model flat
extrn _g_cambase:dword, _g_viewmat:dword
extrn _g_maxscale:dword, _g_invz:dword
extrn _g_jhpxcenter:dword, _g_jhpycenter:dword

.code
public asm_transform_vec_, asm_rotate_vec_, asm_transform_proj_vec_

one dd 1.0

view_transform macro
        mov     ebx,_g_cambase
        fld     dword ptr [eax]
        fsub    dword ptr [ebx]
        fld     dword ptr [eax+4]
        fsub    dword ptr [ebx+4]
        fld     dword ptr [eax+8]
        fsub    dword ptr [ebx+8]

        mov     ebx,_g_viewmat
        fld     st(2)
        fmul    dword ptr [ebx]
        fld     st(3)
        fmul    dword ptr [ebx+4]
        fxch    st(4)
        fmul    dword ptr [ebx+8]
        fld     st(3)
        fmul    dword ptr [ebx+12]
        fld     st(4)
        fmul    dword ptr [ebx+16]
        fxch    st(5)
        fmul    dword ptr [ebx+20]
        fxch    st(1)
        faddp   st(3),st
        fxch    st(4)
        faddp   st(5),st
        faddp   st(3),st
        fld     st(1)
        fmul    dword ptr [ebx+24]
        fld     st(2)
        fmul    dword ptr [ebx+28]
        fxch    st(3)
        fmul    dword ptr [ebx+32]
        fxch    st(1)
        faddp   st(2),st
        fxch    st(2)
        faddp   st(4),st
        fxch    st(1)
        faddp   st(2),st
endm

asm_transform_vec_ proc near
        push    ebx
        view_transform
        fstp    dword ptr [edx]
        fxch    st(1)
        fstp    dword ptr [edx+4]
        fstp    dword ptr [edx+8]
        pop     ebx
        ret
asm_transform_vec_ endp

rotate_row macro coord,row
        fld     dword ptr [eax+coord]
        fmul    dword ptr [ebx+row]
        fld     dword ptr [eax+coord]
        fmul    dword ptr [ebx+row+4]
        fld     dword ptr [eax+coord]
        fmul    dword ptr [ebx+row+8]
endm

add_row macro
        fxch    st(2)
        faddp   st(5),st
        faddp   st(3),st
        faddp   st(1),st
endm

asm_rotate_vec_ proc near
        rotate_row 0,0
        rotate_row 4,12
        add_row
        rotate_row 8,24
        add_row
        fxch    st(2)
        fstp    dword ptr [edx]
        fstp    dword ptr [edx+4]
        fstp    dword ptr [edx+8]
        ret
asm_rotate_vec_ endp

asm_transform_proj_vec_ proc near
        push    ebx
        view_transform
        fmul    _g_maxscale
        fxch    st(2)
        fmul    _g_maxscale
        fxch    st(1)
        fst     dword ptr [edx+8]
        fdivr   dword ptr cs:one
        fxch    st(2)
        fmul    st,st(2)
        fxch    st(1)
        fmul    st,st(2)
        fld     _g_jhpycenter
        fxch    st(2)
        fadd    _g_jhpxcenter
        fxch    st(1)
        fsubp   st(2),st
        fstp    dword ptr [edx]
        fstp    dword ptr [edx+4]
        fstp    _g_invz
        pop     ebx
        ret
asm_transform_proj_vec_ endp
end
