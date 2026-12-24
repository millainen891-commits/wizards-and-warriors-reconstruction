.386
.387
.model flat
extrn _edge_aftertail:byte, _edgetail:byte
extrn _psurfstacknext:dword, _g_spans:dword, _g_y:dword

edge_x          equ 00h
edge_dx         equ 04h
edge_light      equ 0ch
edge_dlight     equ 10h
edge_next       equ 18h
edge_prev       equ 1ch
surf_next       equ 00h
surf_prev       equ 04h
surf_pending    equ 0ch
surf_start      equ 14h
surf_key        equ 18h
surf_count      equ 1ch
surf_light_x    equ 24h
surf_light      equ 28h
span_next       equ 00h
span_x          equ 04h
span_y          equ 08h
span_width      equ 0ch
span_stride     equ 20h

.code
public asm_ael_leading_edge_

advance_edge macro current, following, xpos, prior, disorder
        fld     dword ptr [current+edge_dlight]
        fadd    dword ptr [current+edge_light]
        mov     xpos,[current+edge_x]
        mov     ebx,[current+edge_dx]
        add     xpos,ebx
        fstp    dword ptr [current+edge_light]
        mov     following,[current+edge_next]
        mov     [current+edge_x],xpos
        cmp     xpos,prior
        ifnb <disorder>
        jl      disorder
        endif
endm

step_active_edges label near
        pushad
        mov     edx,eax
        mov     esi,[edx+edge_prev]
reload_x:
        mov     edi,[esi+edge_x]
next_group:
        advance_edge edx,esi,eax,edi,insert_edge
        advance_edge esi,edx,edi,eax,swap_edges
        advance_edge edx,esi,eax,edi,insert_edge
        advance_edge esi,edx,edi,eax
        jge     next_group
swap_edges:
        mov     ebx,edx
        mov     eax,edi
        mov     edx,esi
        mov     esi,ebx
insert_edge:
        cmp     edx,offset _edge_aftertail
        je      edges_done
        mov     ecx,[edx+edge_prev]
        mov     ebx,[edx+edge_next]
        mov     edi,[ecx+edge_prev]
        mov     [esi+edge_prev],ecx
        mov     [ecx+edge_next],ebx
seek_position:
        mov     ecx,[edi+edge_prev]
        mov     ebx,[edi+edge_x]
        cmp     eax,ebx
        jge     link_edge
        mov     edi,[ecx+edge_prev]
        mov     ebx,[ecx+edge_x]
        cmp     eax,ebx
        jl      seek_position
        mov     edi,ecx
link_edge:
        mov     ebx,[edi+edge_next]
        mov     [edx+edge_prev],edi
        mov     [edx+edge_next],ebx
        mov     [edi+edge_next],edx
        mov     [ebx+edge_prev],edx
        mov     edx,esi
        mov     esi,[esi+edge_prev]
        cmp     edx,offset _edgetail
        jne     reload_x
edges_done:
        popad
        ret

asm_ael_leading_edge_ proc near
        pushad
        push    ebp
        mov     ebx,[eax+surf_count]
        mov     edi,edx
        mov     esi,eax
        test    ebx,ebx
        jnz     already_active
        mov     ecx,[edi+edge_x]
        inc     ebx
        shr     ecx,16
        fld     dword ptr [edi+edge_light]
        mov     [esi+surf_count],ebx
        fstp    dword ptr [esi+surf_light]
        mov     [esi+surf_light_x],ecx
        mov     edi,_psurfstacknext
        mov     eax,[esi+surf_key]
        mov     ebx,[edi+surf_key]
        cmp     eax,ebx
        jge     new_front
find_surface:
        mov     edi,[edi+surf_next]
        mov     ebx,[edi+surf_key]
        cmp     eax,ebx
        jl      find_surface
        jmp     insert_surface
new_front:
        mov     [esi+surf_start],ecx
        mov     edx,[edi+surf_start]
        cmp     ecx,edx
        jle     insert_surface
        mov     ebp,_g_spans
        sub     ecx,edx
        mov     [ebp+span_x],edx
        mov     [ebp+span_width],ecx
        mov     ebx,_g_y
        mov     ecx,[edi+surf_pending]
        mov     [ebp+span_y],ebx
        mov     [ebp+span_next],ecx
        mov     [edi+surf_pending],ebp
        add     ebp,span_stride
        mov     _g_spans,ebp
insert_surface:
        mov     [esi+surf_next],edi
        mov     eax,[edi+surf_prev]
        mov     [esi+surf_prev],eax
        mov     [eax+surf_next],esi
        mov     [edi+surf_prev],esi
surface_done:
        pop     ebp
        popad
        ret
already_active:
        inc     ebx
        mov     [esi+surf_count],ebx
        jmp     surface_done
asm_ael_leading_edge_ endp
end
