.386
.model flat
.code
public asm_TerrainFillZBuf_
public asm_TerrainStipleEvenFillZBuf_
public asm_TerrainStipleOddFillZBuf_

step_z macro
        add     ebp,ebx
        add     eax,2
        mov     edx,ebp
        test    ecx,ecx
endm

write_z macro
        shr     edx,16
        dec     ecx
        mov     [eax],dx
        step_z
endm

asm_TerrainFillZBuf_ proc near
        push    ebp
        mov     ebp,edx
fill_row:
        write_z
        jnz     fill_row
        pop     ebp
        ret
asm_TerrainFillZBuf_ endp

asm_TerrainStipleEvenFillZBuf_ proc near
        push    ebp
        mov     ebp,edx
even_row:
        write_z
        jz      even_done
        dec     ecx
        step_z
        jnz     even_row
even_done:
        pop     ebp
        ret
asm_TerrainStipleEvenFillZBuf_ endp

asm_TerrainStipleOddFillZBuf_ proc near
        push    ebp
        mov     ebp,edx
odd_row:
        dec     ecx
        step_z
        jz      odd_done
        write_z
        jnz     odd_row
odd_done:
        pop     ebp
        ret
asm_TerrainStipleOddFillZBuf_ endp
end
