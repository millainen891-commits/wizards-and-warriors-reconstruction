.386
.387
.model flat
extrn _g_maxRGBval:dword, _g_tableptr:dword, _g_RGBvalue:dword
extrn _g_origPct:dword, _g_fRed:dword, _g_fGreen:dword, _g_fBlue:dword
extrn _pxc_Cwidth:dword, _pxc_surf:dword, _pxc_Zwidth:dword, _pxc_zsurf:dword
extrn _pxc_ztable:dword, _pxc_tables:dword, _pxc_width:dword, _pxc_height:dword
.data
mixed_red   dd 0
mixed_green dd 0
mixed_blue  dd 0
component   dd 0
.code
public pix_set_ctable_565_, pix_set_ctable_555_, pix_mix_rgb_

save_registers macro
        push eax
        push edx
        push ebx
        push ecx
        push esi
        push edi
        push ebp
endm

restore_registers macro
        pop ebp
        pop edi
        pop esi
        pop ecx
        pop ebx
        pop edx
        pop eax
endm

blend_channel macro value, tint
        mov component,value
        fild component
        fmul _g_origPct
        fadd tint
endm

build_color_table macro red_mask, red_down, green_mask, green_down, red_up, green_out
        local next_color
        save_registers
        mov ecx,_g_maxRGBval
        mov ebx,_g_tableptr
        mov ebp,_g_RGBvalue
        mov edi,ebx
next_color:
        mov eax,ebp
        mov ebx,ebp
        and eax,red_mask
        mov edx,ebx
        shr eax,red_down
        and ebx,green_mask
        and edx,1fh
        shr ebx,green_down
        shl edx,3
        blend_channel eax,_g_fRed
        blend_channel ebx,_g_fGreen
        blend_channel edx,_g_fBlue
        fistp mixed_blue
        fistp mixed_green
        fistp mixed_red
        mov eax,mixed_red
        shr eax,3
        shl eax,red_up
        mov ebx,mixed_green
        shr ebx,green_out
        shl ebx,5
        add eax,ebx
        mov ebx,mixed_blue
        shr ebx,3
        add eax,ebx
        mov [edi],ax
        add ebp,1
        add edi,2
        cmp ebp,ecx
        jl next_color
        restore_registers
        ret
endm

pix_set_ctable_565_ proc near
        build_color_table 0f800h,8,07e0h,3,11,2
pix_set_ctable_565_ endp

pix_set_ctable_555_ proc near
        build_color_table 07c00h,7,03e0h,2,10,3
pix_set_ctable_555_ endp

pix_mix_rgb_ proc near
        save_registers
        xor ecx,ecx
mix_row:
        mov eax,_pxc_Cwidth
        mul ecx
        add eax,_pxc_surf
        mov esi,eax
        mov eax,_pxc_Zwidth
        mul ecx
        add eax,_pxc_zsurf
        mov edi,eax
        xor ebp,ebp
        xor eax,eax
        xor ebx,ebx
mix_pixel:
        xor edx,edx
        mov dx,[edi]
        add edx,_pxc_ztable
        mov al,[edx]
        cmp eax,0ffh
        je next_pixel
        shl eax,17
        mov bx,[esi]
        add eax,_pxc_tables
        mov ebx,[eax+ebx*2]
        mov [esi],bx
next_pixel:
        add edi,2
        add esi,2
        add ebp,1
        xor eax,eax
        xor ebx,ebx
        cmp ebp,_pxc_width
        jl mix_pixel
        add ecx,1
        cmp ecx,_pxc_height
        jl mix_row
        restore_registers
        ret
pix_mix_rgb_ endp
end
