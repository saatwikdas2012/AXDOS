// the bugs are almost all fixed
#define bool  _Bool
#define true  1
#define false 0
#define VGA_HEIGHT 25
#define VGA_WIDTH 80
#define VGA_MEMORY 0xb8000
#define UP 0x01
#define DOWN 0x02
#define RIGHT 0x03
#define LEFT 0x04
#define EXT 0x05

int cursor_x = 0;
int cursor_y = 0;
bool shift_pressed = false;
bool ctrl_pressed = false;

char cmd_history[32][256];
int entries = 0;

typedef struct FAT16_BPB {
    unsigned char jmp[3];
    unsigned char oem_name[8];
    unsigned short bps;
    unsigned char spc;
    unsigned short reserved_secs;
    unsigned char FATs;
    unsigned short root_entries;
    unsigned short total_secs;
    unsigned char media_desc;
    unsigned short spf;
    unsigned short spt;
    unsigned short heads;
    unsigned long hidden_secs;
    unsigned long total_big_secs;
} __attribute__((packed)) FAT16_BPB;

void test(void);
void newline(void);
void clearscreen(void);
void scroll(void);
static inline unsigned char inbyte(unsigned short port);
static inline void outbyte(unsigned short port, unsigned char value);
static inline unsigned short inword(unsigned short port);
static inline void outword(unsigned short port, unsigned short value);
void update_cursor(void);
void disk_read(unsigned long lba, unsigned char sector_count, unsigned short *target);
void disk_write(unsigned long lba, unsigned char sector_count, unsigned short *source);
unsigned char short_byte(unsigned short *buffer, int offset);
unsigned short short_short(unsigned short *buffer, int offset);
unsigned long short_long(unsigned short *buffer, int offset);
FAT16_BPB parse_bpb(void);
unsigned char keyboard_read(void);
char scan_char(unsigned char c);
char *scan(char *prompt, int size, bool cmd);
void putchar(char ch);
void print(char *word);
void intro(void);
void strcpy(char *str1, char *str2);
bool strcmp(char *str1, char *str2);
bool strcnt(char *str1, char *str2);
void set_text_color(char *color);
void set_background_color(char *color);
int strlen(char *str);

volatile unsigned short* video_memory = (volatile unsigned short*)VGA_MEMORY;
short text_color = 0x0f00;
short background_color = 0x0000;

void main(void) {
	clearscreen();
    print("Starting AXDOS...\n");
    unsigned short font_config[256];
    disk_read(36,1,font_config);
    if (font_config[0] == 0x0000 && font_config[1] == 0x0000) {
        font_config[0] = text_color;
        font_config[1] = background_color;
        disk_write(36,1,font_config);
    } else {
        text_color = font_config[0];
        background_color = font_config[1];
    }
    clearscreen();
    print("Starting AXDOS...\n");
    outbyte(0x3d4, 0x0a);
    outbyte(0x3d5, 0x0e);
    outbyte(0x3d4, 0x0b);
    outbyte(0x3d5, 0x0f);
    FAT16_BPB bpb = parse_bpb();
    print("Read test: If you see \'AXDOS\' below, the system is working as intended.\n");
    print((char *)bpb.oem_name);
    print("\n");
    unsigned short msg[256];
    unsigned short ret[256];
    unsigned char ret_msg[6];
    msg[0] = 0x6548;
    msg[1] = 0x6c6c;
    msg[2] = 0x006f;
    print("Write test: If you see \'Hello\' below, the system is working as intended.\n");
    disk_write(35,1,msg);
    disk_read(35,1,ret);
    for (int i = 0; i < 6; i++){
        ret_msg[i] = short_byte(ret,i);
    }
    print((char *)ret_msg);
    print("\n");
    msg[0] = 0x6554;
    msg[1] = 0x7473;
    msg[2] = 0x0000;
    disk_write(35,1,msg);
    scan("Press enter to continue...", 5, false);
    clearscreen();
	intro();
    while(true){
		char *command = scan("AXDOS> ", 256, true);
        strcpy(cmd_history[entries],command);
        entries++;
		if (strcnt("echo ", command)){
			for (int i = 5; command[i] != '\0'; i++){
				putchar(command[i]);
			}
			putchar('\n');
		} else if (strcmp(command, "ver")){
			print("Advanced eXecutive Disk Operating System\nAlpha 1.0, 2026\n");
		} else if (strcmp(command, "help")){
			print(" AXDOS - Help & Commands\n =======================\n\n Available Commands:\n\n  help   - Displays this help message.\n  echo   - Displays the text you type.\n  ver    - Displays the current AXDOS version.\n  stop   - Shuts down AXDOS.\n  cls    - Clears the screen.\n  color  - Change your color scheme.\n\n Usage:\n  Type a command and press ENTER to execute it.\n\n =======================\n        AXDOS OS\n");
		} else if (strcmp(command, "stop")){
			clearscreen();
			print("Please wait while your computer shuts down...\n");
            outbyte(0x3d4,0x0a);
            outbyte(0x3d5,0x20);
            unsigned short font_save[256] = {0};
            font_save[0] = text_color;
            font_save[1] = background_color;
            disk_write(36,1,font_save);
            print("It\'s now safe to power off your computer.\n");
			while(true){
				__asm__ __volatile__("hlt");
			}
			break;
		} else if (strcmp(command, "cls")){
			clearscreen();
		} else if (strcmp(command, "color")) {
			print(" AXDOS - Color Settings\n ======================\n\n Available Colors:\n\n [01] Black\n [02] Blue\n [03] Green\n [04] Cyan\n [05] Red\n [06] Magenta\n [07] Brown\n [08] Light Gray\n [09] Dark Gray\n [10] Light Blue\n [11] Light Green\n [12] Light Cyan\n [13] Light Red\n [14] Pink\n [15] Yellow\n [16] White\n\n =======================\n        AXDOS OS\n");
			char newtext[32];
            char newback[32];
            char *input = scan("New text color (all lowercase): ", 32, false);
            strcpy(newtext,input);
			input = scan("New background color (all lowercase): ", 32, false);
            strcpy(newback,input);
            set_text_color(newtext);
            set_background_color(newback);
			clearscreen();
            print("This color scheme will not save unless you properly shutdown the system before  turning off the device with the \'stop\' command.\n");
		} else if (strcmp(command, "test")) {
            test();
        } else if (command[0] == '\0'){
			continue;
		} else {
			print("Command not recognized.\n");
		}
	}
}

void test(void){
    unsigned short ret[256];
    unsigned char ret_msg[5];
    print("Write test: If you see \'Test\' below, the system is working as intended.\n");
    disk_read(35,1,ret);
    for (int i = 0; i < 5; i++){
        ret_msg[i] = short_byte(ret,i);
    }
    print((char *)ret_msg);
    print("\n");
    scan("Press enter to continue...", 5, false);
}

void newline(void){
    cursor_x = 0;
    cursor_y++;
}

void clearscreen(void){
	cursor_x = 0;
	cursor_y = 0;
	for (int i = 0; i < (VGA_HEIGHT * VGA_WIDTH); i++){
		video_memory[i] = (unsigned short)'\0' | text_color | background_color;
	}
    update_cursor();
}

void scroll(void){
	for (int i = 0; i < VGA_HEIGHT; i++){
		for (int j = 0; j < VGA_WIDTH; j++){
			video_memory[i*VGA_WIDTH+j]=video_memory[(i+1)*VGA_WIDTH+j];
		}
	}
	for (int i = 0; i < VGA_WIDTH; i++){
		video_memory[VGA_HEIGHT*VGA_WIDTH+i]=(unsigned short)' ' | text_color | background_color;
	}
	cursor_y = VGA_HEIGHT-1;
}

static inline unsigned char inbyte(unsigned short port){
	unsigned char result;
	__asm__ __volatile__(
		"inb %1, %0"
		: "=a" (result)
		: "d" (port)
	);

	return result;
}

static inline void outbyte(unsigned short port, unsigned char value){
	__asm__ __volatile__(
		"outb %0, %1"
		:
		: "a" (value), "d" (port)
	);
}

static inline unsigned short inword(unsigned short port){
    unsigned short result;
    __asm__ __volatile__(
        "inw %1, %0"
        :"=a"(result)
        :"Nd" (port)
    );
    return result;
}

static inline void outword(unsigned short port, unsigned short value){
    __asm__ __volatile__(
        "outw %0, %1"
        :
        :"a" (value), "Nd" (port)
    );
}

void update_cursor(void){
    unsigned short position = cursor_y * VGA_WIDTH + cursor_x;
    outbyte(0x3d4, 0x0f);
    outbyte(0x3d5, (unsigned char)(position & 0xff));
    outbyte(0x3d4, 0x0e);
    outbyte(0x3d5, (unsigned char)((position >> 8) & 0xff));
}

void disk_read(unsigned long lba, unsigned char sector_count, unsigned short *target){
    while (inbyte(0x1f7) & 0x80){continue;}
    outbyte(0x1f6, 0xe0 | ((lba >> 24) & 0x0f));
    outbyte(0x1f2, sector_count);
    outbyte(0x1f3, (unsigned char)(lba & 0xff));
    outbyte(0x1f4, (unsigned char)(lba >> 8));
    outbyte(0x1f5, (unsigned char)(lba >> 16));
    outbyte(0x1f7, 0x20);

    for (int i = 0; i < sector_count; i++){
        unsigned char status;
        do {
            status = inbyte(0x1f7);
        } while ((status & 0x80) || !(status & 0x08));

        for (int j = 0; j < 256; j++){
            target[i*256+j] = inword(0x1f0);
        }
    }
}

void disk_write(unsigned long lba, unsigned char sector_count, unsigned short *source){
    while (inbyte(0x1f7) & 0x80){continue;}
    outbyte(0x1f6,0xe0 | ((lba >> 24) & 0x0f));
    outbyte(0x1f2, sector_count);
    outbyte(0x1f3, (unsigned char)(lba & 0xff));
    outbyte(0x1f4, (unsigned char)(lba >> 8));
    outbyte(0x1f5, (unsigned char)(lba >> 16));
    outbyte(0x1f7, 0x30);

    for (int i = 0; i < sector_count; i++){
        unsigned char status;
        do {
            status = inbyte(0x1f7);
        } while ((status & 0x80) || !(status & 0x08));

        for (int j = 0; j < 256; j++){
            outword(0x1f0, source[i*256+j]);
        }
    }

    outbyte(0x1f7, 0xe7);
    while (inbyte(0x1f7) & 0x80){continue;}
}

unsigned char short_byte(unsigned short *buffer, int offset){
    return (unsigned char)(buffer[offset/2] >> ((offset % 2) * 8));
}

unsigned short short_short(unsigned short *buffer, int offset){
    return short_byte(buffer, offset) | ((unsigned short)short_byte(buffer, offset+1) << 8);
}

unsigned long short_long(unsigned short *buffer, int offset){
    return (unsigned long)short_byte(buffer, offset) | ((unsigned long)short_byte(buffer, offset+1) << 8) | ((unsigned long)short_byte(buffer, offset+2) << 16) | ((unsigned long)short_byte(buffer,offset+3) << 24);
}

FAT16_BPB parse_bpb(void){
    FAT16_BPB bpb = {0};
    unsigned short bootsec[256];
    disk_read(0,1,bootsec);

    for (int i = 0; i < 3; i++){
        bpb.jmp[i] = short_byte(bootsec, i);
    }

    for (int i = 0; i < 8; i++){
        bpb.oem_name[i] = short_byte(bootsec, i+3);
    }

    bpb.bps = short_short(bootsec, 11);
    bpb.spc = short_byte(bootsec, 13);
    bpb.reserved_secs = short_short(bootsec, 14);
    bpb.FATs = short_byte(bootsec, 16);
    bpb.root_entries = short_short(bootsec, 17);
    bpb.total_secs = short_short(bootsec, 19);
    bpb.media_desc = short_byte(bootsec, 21);
    bpb.spf = short_short(bootsec, 22);
    bpb.spt = short_short(bootsec, 24);
    bpb.heads = short_short(bootsec, 26);
    bpb.hidden_secs = short_long(bootsec, 28);
    bpb.total_big_secs = short_long(bootsec, 32);

    return bpb;
}

unsigned char keyboard_read(void){
	bool status = inbyte(0x64) & 0x01;
	if (status){
		return inbyte(0x60);
	} else{
		return 0x00;
	}
}

char scan_char(unsigned char c){
	if (c == 0x00){return '\0';}
	else if (c == 0x2a || c == 0x36){
		shift_pressed=true;
		return '\0';
	}
	else if (c == 0xaa || c == 0xb6){
		shift_pressed=false;
		return '\0';
	}
	else if (c == 0x1d){
		ctrl_pressed=true;
		return '\0';
	}
	else if (c == 0x9d){
		ctrl_pressed=false;
		return '\0';
	}

	else if (shift_pressed){
		if (c == 0x1e){return 'A';}
		else if (c == 0x30){return 'B';}
		else if (c == 0x2e){return 'C';}
		else if (c == 0x20){return 'D';}
		else if (c == 0x12){return 'E';}
		else if (c == 0x21){return 'F';}
		else if (c == 0x22){return 'G';}
		else if (c == 0x23){return 'H';}
		else if (c == 0x17){return 'I';}
		else if (c == 0x24){return 'J';}
		else if (c == 0x25){return 'K';}
		else if (c == 0x26){return 'L';}
		else if (c == 0x32){return 'M';}
		else if (c == 0x31){return 'N';}
		else if (c == 0x18){return 'O';}
		else if (c == 0x19){return 'P';}
		else if (c == 0x10){return 'Q';}
		else if (c == 0x13){return 'R';}
		else if (c == 0x1f){return 'S';}
		else if (c == 0x14){return 'T';}
		else if (c == 0x16){return 'U';}
		else if (c == 0x2f){return 'V';}
		else if (c == 0x11){return 'W';}
		else if (c == 0x2d){return 'X';}
		else if (c == 0x15){return 'Y';}
		else if (c == 0x2c){return 'Z';}
		else if (c == 0x39){return ' ';}
		else if (c == 0x02){return '!';}
		else if (c == 0x03){return '@';}
		else if (c == 0x04){return '#';}
		else if (c == 0x05){return '$';}
		else if (c == 0x06){return '%';}
		else if (c == 0x07){return '^';}
		else if (c == 0x08){return '&';}
		else if (c == 0x09){return '*';}
		else if (c == 0x0a){return '(';}
		else if (c == 0x0b){return ')';}
		else if (c == 0x0d){return '+';}
		else if (c == 0x29){return '~';}
		else if (c == 0x1a){return '{';}
		else if (c == 0x1b){return '}';}
		else if (c == 0x2b){return '|';}
		else if (c == 0x27){return ':';}
		else if (c == 0x28){return '\"';}
		else if (c == 0x33){return '<';}
		else if (c == 0x34){return '>';}
		else if (c == 0x35){return '?';}
		else if (c == 0x0c){return '_';}
		else if (c == 0x1c){return '\n';}
		else {return '\0';}
	} else if (!shift_pressed){
		if (c == 0x1e){return 'a';}
		else if (c == 0x30){return 'b';}
		else if (c == 0x2e){return 'c';}
		else if (c == 0x20){return 'd';}
		else if (c == 0x12){return 'e';}
		else if (c == 0x21){return 'f';}
		else if (c == 0x22){return 'g';}
		else if (c == 0x23){return 'h';}
		else if (c == 0x17){return 'i';}
		else if (c == 0x24){return 'j';}
		else if (c == 0x25){return 'k';}
		else if (c == 0x26){return 'l';}
		else if (c == 0x32){return 'm';}
		else if (c == 0x31){return 'n';}
		else if (c == 0x18){return 'o';}
		else if (c == 0x19){return 'p';}
		else if (c == 0x10){return 'q';}
		else if (c == 0x13){return 'r';}
		else if (c == 0x1f){return 's';}
		else if (c == 0x14){return 't';}
		else if (c == 0x16){return 'u';}
		else if (c == 0x2f){return 'v';}
		else if (c == 0x11){return 'w';}
		else if (c == 0x2d){return 'x';}
		else if (c == 0x15){return 'y';}
		else if (c == 0x2c){return 'z';}
		else if (c == 0x39){return ' ';}
		else if (c == 0x02){return '1';}
		else if (c == 0x03){return '2';}
		else if (c == 0x04){return '3';}
		else if (c == 0x05){return '4';}
		else if (c == 0x06){return '5';}
		else if (c == 0x07){return '6';}
		else if (c == 0x08){return '7';}
		else if (c == 0x09){return '8';}
		else if (c == 0x0a){return '9';}
		else if (c == 0x0b){return '0';}
		else if (c == 0x0d){return '=';}
		else if (c == 0x29){return '`';}
		else if (c == 0x1a){return '[';}
		else if (c == 0x1b){return ']';}
		else if (c == 0x2b){return '\\';}
		else if (c == 0x27){return ';';}
		else if (c == 0x28){return '\'';}
		else if (c == 0x33){return ',';}
		else if (c == 0x34){return '.';}
		else if (c == 0x35){return '/';}
		else if (c == 0x0c){return '-';}
		else if (c == 0x1c){return '\n';}
		else if (c == 0x0e){return '\b';}
        else if (c == 0x48){return UP;}
        else if (c == 0x50){return DOWN;}
        else if (c == 0x4d){return RIGHT;}
        else if (c == 0x4b){return LEFT;}
        else if (c == 0xe0){return EXT;}
		else {return '\0';}
	} else {return '\0';}
}

// arrow keys are almost fixed but messed up a lil
char *scan(char *prompt, int size, bool cmd){
    if (size > 1024) {
        print("Error: Scan size exceeds one kilobyte.");
        return "error";
    }
	print(prompt);
	char user_in;
    int current_entry = 0;
	static char str[1024];
    bool extended = false;
    int length = 0;
    int cursor = length;
    for (int j = 0; j < size; j++){
        str[j] = '\0';
    }
	while (length < size - 1){
		user_in = scan_char(keyboard_read());
        if (user_in == EXT){
            extended = true;
            continue;
        }
        if (user_in == '\n'){break;}
		if (user_in == '\0'){continue;}
		if (user_in == '\b'){
			if (length == 0 || cursor == 0){
				continue;
			}
			putchar(user_in);
            if (cursor == length){
                str[cursor-1] = '\0';
                length--;
                cursor--;
            } else {
                for (int j = cursor; str[j] != '\0'; j++){
                    str[j] = str[j+1];
                }
                for (int j = 0; j < length; j++){
                    print("\b");
                }
                print(str);
                length = strlen(str);
                cursor_x = cursor_x - (length-cursor);
                update_cursor();
            }
			continue;
		}
        if (extended){
            if (user_in == LEFT){
                if (length == 0){
                    continue;
                }
                putchar(user_in);
                cursor--;
                continue;
            }
            if (user_in == RIGHT){
                if (cursor == length || cursor == 0){
                    continue;
                }
                putchar(user_in);
                cursor++;
                continue;
            }
            if (cmd) {
                if (user_in == UP){
                    if (entries == 0 || current_entry > entries){
                        continue;
                    }
                    int offset = entries - current_entry;
                    for (int j = 0; j < length; j++){
                        putchar('\b');
                    }
                    for (int j = 0; j < size; j++){
                        str[j] = '\0';
                    }
                    print(cmd_history[offset]);
                    strcpy(str,cmd_history[offset]);
                    length = strlen(cmd_history[offset]);
                    cursor = length;
                    current_entry++;
                    continue;
                }
                if (user_in == DOWN){
                    if (current_entry == 0){
                        continue;
                    } else if (current_entry == 1){
                        for (int j = 0; j < length; j++){
                            putchar('\b');
                        }
                        for (int j = 0; j < size; j++){
                            str[j] = '\0';
                        }
                        cursor = 0;
                        length = 0;
                        current_entry--;
                        continue;
                    }
                    current_entry--;
                    int offset = entries - current_entry;
                    for (int j = 0; j < length; j++){
                        putchar('\b');
                    }
                    for (int j = 0; j < size; j++){
                        str[j] = '\0';
                    }
                    print(cmd_history[offset]);
                    strcpy(str,cmd_history[offset]);
                    length = strlen(cmd_history[offset]);
                    cursor = length;
                    continue;
                }
            } else if (user_in == DOWN || user_in == UP) {continue;}
            extended = false;
        }
		str[cursor] = user_in;
		putchar(user_in);
        if(cursor == length){length++;}
        cursor++;
	}
	putchar('\n');
	return str;
}

void putchar(char ch) {
	if (ch == '\0'){
		return;
	}
	if (ch == '\n'){
        newline();
        return;
    }
	if (ch == '\b'){
		if (cursor_x == 0){
			cursor_y--;
			cursor_x = VGA_WIDTH;
		} else{cursor_x--;}
		video_memory[cursor_y * VGA_WIDTH + cursor_x] = (unsigned short)0 | (text_color | background_color);
		update_cursor();
        return;
	}
    if (ch == LEFT){
        if (cursor_x == 0){
            cursor_y--;
            cursor_x = VGA_WIDTH;
        } else{cursor_x--;}
        update_cursor();
        return;
    }
    if (ch == RIGHT){
        if (cursor_x == VGA_WIDTH){
            cursor_y++;
            cursor_x = 0;
        } else{cursor_x++;}
        update_cursor();
        return;
    }

    int offset = cursor_y * VGA_WIDTH + cursor_x;
	video_memory[offset] = (unsigned short)ch | (text_color | background_color);

    cursor_x++;
    if (cursor_x >= VGA_WIDTH){
        newline();
    }
	if (cursor_y >= VGA_HEIGHT){
		scroll();
	}
    update_cursor();
}

void print(char *word) {
    for (int i = 0; word[i] != 0; i++) {
        putchar(word[i]);
    }
}

void intro(void){
    short old_text = text_color;
    short old_back = background_color;
    print("Welcome to ");
    set_background_color("white");
    set_text_color("red");
    print("\n   A   ");
    set_text_color("cyan");
    print("X   X ");
    set_text_color("red");
    print("DDDD   ");
    set_text_color("cyan");
    print("OOO   ");
    set_text_color("red");
    print("SSSS \n");
    print("  A A   ");
    set_text_color("cyan");
    print("X X  ");
    set_text_color("red");
    print("D   D ");
    set_text_color("cyan");
    print("O   O ");
    set_text_color("red");
    print("S     \n");
    print(" AAAAA   ");
    set_text_color("cyan");
    print("X   ");
    set_text_color("red");
    print("D   D ");
    set_text_color("cyan");
    print("O   O  ");
    set_text_color("red");
    print("SSS  \n");
    print(" A   A  ");
    set_text_color("cyan");
    print("X X  ");
    set_text_color("red");
    print("D   D ");
    set_text_color("cyan");
    print("O   O     ");
    set_text_color("red");
    print("S \n ");
    print("A   A ");
    set_text_color("cyan");
    print("X   X ");
    set_text_color("red");
    print("DDDD   ");
    set_text_color("cyan");
    print("OOO  ");
    set_text_color("red");
    print("SSSS  \n");
    text_color = old_text;
    background_color = old_back;
    print("The ");
    set_background_color("white");
    set_text_color("cyan");
    print("Advanced ");
    set_text_color("red");
    print("eXecutive ");
    set_text_color("cyan");
    print("Disk ");
    set_text_color("red");
    print("Operating ");
    set_text_color("cyan");
    print("System");
    text_color = old_text;
    background_color = old_back;
    print(", Alpha 1.0\n");
	print("Type help for a list of commands.\n");
}

void set_text_color(char *color){
	if(strcmp(color, "black")){
		text_color = 0x0000;
	} else if(strcmp(color, "blue")){
		text_color = 0x0100;
	} else if(strcmp(color, "green")){
		text_color = 0x0200;
	} else if(strcmp(color, "cyan")){
		text_color = 0x0300;
	} else if(strcmp(color, "red")){
		text_color = 0x0400;
	} else if(strcmp(color, "magenta")){
		text_color = 0x0500;
	} else if(strcmp(color, "brown")){
		text_color = 0x0600;
	} else if(strcmp(color, "light gray")){
		text_color = 0x0700;
	} else if(strcmp(color, "dark gray")){
		text_color = 0x0800;
	} else if(strcmp(color, "light blue")){
		text_color = 0x0900;
	} else if(strcmp(color, "light green")){
		text_color = 0x0a00;
	} else if(strcmp(color, "light cyan")){
		text_color = 0x0b00;
	} else if(strcmp(color, "light red")){
		text_color = 0x0c00;
	} else if(strcmp(color, "pink")){
		text_color = 0x0d00;
	} else if(strcmp(color, "yellow")){
		text_color = 0x0e00;
	} else if(strcmp(color, "white")){
		text_color = 0x0f00;
	} else{
		print("Invalid Argument: Undefined Color");
	}
}

void set_background_color(char *color){
	if(strcmp(color, "black")){
		background_color = 0x0000;
	} else if(strcmp(color, "blue")){
		background_color = 0x1000;
	} else if(strcmp(color, "green")){
		background_color = 0x2000;
	} else if(strcmp(color, "cyan")){
		background_color = 0x3000;
	} else if(strcmp(color, "red")){
		background_color = 0x4000;
	} else if(strcmp(color, "magenta")){
		background_color = 0x5000;
	} else if(strcmp(color, "brown")){
		background_color = 0x6000;
	} else if(strcmp(color, "light gray")){
		background_color = 0x7000;
	} else if(strcmp(color, "dark gray")){
		background_color = 0x8000;
	} else if(strcmp(color, "light blue")){
		background_color = 0x9000;
	} else if(strcmp(color, "light green")){
		background_color = 0xa000;
	} else if(strcmp(color, "light cyan")){
		background_color = 0xb000;
	} else if(strcmp(color, "light red")){
		background_color = 0xc000;
	} else if(strcmp(color, "pink")){
		background_color = 0xd000;
	} else if(strcmp(color, "yellow")){
		background_color = 0xe000;
	} else if(strcmp(color, "white")){
		background_color = 0xf000;
	} else{
		print("Invalid Argument: Undefined Color");
	}
}

void strcpy(char *str1, char *str2){
	int i = 0;
	while (str2[i] != 0){
		str1[i] = str2[i];
		i++;
	}
	str1[i] = '\0';
	return;
}

bool strcmp(char *str1, char *str2){
	int i = 0;
	while (str1[i] != 0 || str2[i] != 0){
		if (str1[i] != str2[i]){
			return false;
		}
		i++;
	}
	return str1[i] == str2[i];
}

bool strcnt(char *str1, char *str2){
	int i = 0;
	while (str1[i] != 0){
		if (str1[i] != str2[i]){
			return false;
		}
		i++;
	}
	return true;
}

int strlen(char *str){
    int i = 0;
    while (str[i] != '\0'){
        i++;
    }
    return i;
}
