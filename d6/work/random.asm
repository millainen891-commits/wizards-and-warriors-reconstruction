.386
.model flat
.data
seed dd 0

.code
public Random_Seed_, Random_
Random_Seed_ proc near
        mov     seed,eax
        ret
Random_Seed_ endp

Random_ proc near
        push    ecx
        push    edx
        mov     ecx,eax
        mov     eax,seed
        mov     edx,01df5e0dh
        imul    edx
        mov     seed,eax
        shr     eax,16
        imul    eax,ecx
        shr     eax,16
        pop     edx
        pop     ecx
        ret
Random_ endp
end
