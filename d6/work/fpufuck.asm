.386
.387
.model flat
extrn _oldfpucw:word
.data
temporary_cw dw 0
saved_env dd 8 dup(0)

.code
public fpu_mask_exceptions_, fpu_single_precision_, fpu_full_precision_

fpu_mask_exceptions_ proc near
        fnstenv saved_env
        or      saved_env,3fh
        fldenv  saved_env
        ret
fpu_mask_exceptions_ endp

fpu_single_precision_ proc near
        push    ebp
        mov     ebp,esp
        push    eax
        fstcw   _oldfpucw
        mov     ax,_oldfpucw
        and     ah,0f0h
        or      ah,0ch
        mov     temporary_cw,ax
        fldcw   temporary_cw
        pop     eax
        mov     esp,ebp
        pop     ebp
        ret
fpu_single_precision_ endp

fpu_full_precision_ proc near
        fldcw   _oldfpucw
        ret
fpu_full_precision_ endp
end
