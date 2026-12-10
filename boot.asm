; bootloader
; note: will extend bootloader for FAT16 soon
[bits 16]
[org 0x7c00]
KERNEL_LOCATION equ 0x1000

jmp short main
nop

OEM_NAME: db "AXDOS   "
BPS: dw 512
SPC: db 4
RESERVED_SECS: dw 1
FATS: db 2
ROOT_ENTRIES: dw 512
TOTAL_SECS: dw 32768
MEDIA_DESC: db 0xf8
SPF: dw 32
SPT: dw 63
HEADS: dw 16
HIDDEN_SECS: dd 0
TOTAL_BIG_SECS: dd 0
DRIVE_NUMBER: db 0x80
RESERVED: db 0
BOOT_SIGNATURE: db 0x29
VOLUME_ID: dd 0x4158444F
VOLUME_LABEL: db "AXDOS      "
FILESYSTEM: db "FAT16   "


BOOT_DISK: db 0

main:
	mov [BOOT_DISK], dl


	xor ax, ax
	mov es, ax
	mov ds, ax
	mov bp, 0x8000
	mov sp, bp


	mov bx, KERNEL_LOCATION
	mov dh, 20


	mov ah, 0x02
	mov al, dh
	mov ch, 0x00
	mov dh, 0x00
	mov cl, 0x02
	mov dl, [BOOT_DISK]
	int 0x13
	jc disk_error


	mov ah, 0x0
	mov al, 0x3
	int 0x10
	jmp start

disk_msg: db "DISK COULD NOT BE READ", 0

disk_error:
	mov ah, 0x0e
	mov bx, disk_msg
	mov al, [bx]
	jmp print_msg
	print_msg:
		int 0x10
		mov al, [bx]
		cmp al, 0
		jne print_msg
		inc bx
	jmp exit

GDT_Start:
      null_descriptor:
              dd 0
              dd 0
      code_descriptor:
              dw 0xffff
              dw 0
              db 0
              db 0b10011010
              db 0b11001111
              db 0
      data_descriptor:
              dw 0xffff
              dw 0
              db 0
              db 0b10010010
              db 0b11001111
              db 0
      GDT_End:




GDT_Descriptor:
      dw GDT_End - GDT_Start - 1
      dd GDT_Start
      CODE_SEG equ code_descriptor - GDT_Start
      DATA_SEG equ data_descriptor - GDT_Start


start:
   cli
   lgdt [GDT_Descriptor]
   mov eax, cr0
   or eax, 1
   mov cr0, eax
   jmp dword CODE_SEG:start_protected_mode

[bits 32]
start_protected_mode:
      mov ax, DATA_SEG
      mov ds, ax
      mov es, ax
      mov fs, ax
      mov gs, ax
      mov ss, ax
      mov ebp, 0x90000
      mov esp, ebp
      jmp CODE_SEG:KERNEL_LOCATION

exit:
	jmp $

times 510-($-$$) db 0
dw 0xaa55
