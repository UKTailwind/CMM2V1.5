/***************************************************************************
CMM2 MMBasic
AllCommands.h

Copyright 2011-2026 Geoff Graham, Peter Mather and Gerry Allardice.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holders nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

4. The name MMBasic be used when referring to the interpreter in any
   documentation and promotional material and the original copyright message
  be displayed  on the console at startup (additional copyright messages may
   be added).

5. All advertising materials mentioning features or use of this software must
   display the following acknowledgement: This product includes software
   developed by Geoff Graham and Peter Mather.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

*******************************************************************************/
#if !defined(INCLUDE_COMMAND_TABLE) && !defined(INCLUDE_TOKEN_TABLE)
#define RADCONV   (MMFLOAT)57.2957795130823209L	  // Used when converting degrees -> radians and vice versa
#define PI_VALUE  (MMFLOAT)3.14159265358979323L
#define Rad(a)  (((MMFLOAT)a) / RADCONV)
typedef enum {
    MMHRES,
    MMVRES,
    MMVER,
    MMI2C,
	MMFONTHEIGHT,
	MMFONTWIDTH,
	MMHPOS,
	MMVPOS,
    MMERRNO,
    MMERRMSG,
	MMWATCHDOG,
	MMDEVICE,
	MMCMDLINE,
    MMWIDTH,
    MMHEIGHT,
    MMONEWIRE,
    MMFLAGS,
    MMERRLINE,                                                      // appended: the ~() codes above stay as they are
    MMCODE,                                                         // MM.CODE: the stepper's free G-code slots (stepper.c)
    MMUSB,                                                          // MM.USB: the last USB key's HID code (the PicoMite's)
    MMDISPLAY,                                                      // MM.DISPLAY: 1, a display is always there (the PicoMite's)
    MMMOUSE,                                                        // MM.MOUSE: the mouse's channel, -1 if none (Functions.c)
    MMMESSAGE,                                                      // MM.MESSAGE$, MM.ADDRESS$, MM.TOPIC$: the last UDP or MQTT
    MMADDRESS,                                                      // message, its sender and its topic (the PicoMite's network,
    MMTOPIC,                                                        // Src/net)
    MMEND
} Operation;
extern const char* overlaid_functions[];extern volatile int vol_left, vol_right;
int getinttblpos(int tbl[],int pin);
//
void cmd_play(void);
void CloseAudio(int all);
void StopAudio(void);
void audioInterrupt(void);
void CheckAudio(void);
void PWMClose();
void SPIClose(void);
void SPI2Close(void);
//
void cmd_ds18b20(void);
void cmd_DAC(void);
void cmd_ADC(void);
void cmd_turtle(void);
void cmd_onewire(void);
void cmd_memory(void);
void cmd_pwm(void);
void cmd_open(void);
void cmd_close(void);
void cmd_spi(void);
void cmd_spi_2(void);
void cmd_xmodem(void);
void cmd_zmodem(void);
void cmd_erase(void);
void cmd_i2c_2(void);
void cmd_i2c_3(void);
void cmd_humid(void);
void cmd_ws2812(void);
void cmd_bitstream(void);
void cmd_sprite(void);
void cmd_clear(void);
void cmd_continue(void);
void cmd_dim(void);
void cmd_redim(void);
void cmd_csubinterrupt(void);
void cmd_chain(void);
void cmd_keyboard(void);
void cmd_drive(void);
void cmd_library(void);
void cmd_usbmouse(void);
void cmd_gamepad(void);
void cmd_randomize(void);
void cmd_flush(void);
void fun_device_fn(void);
void cmd_tilemap(void);
void cmd_tile(void);
void cmd_device(void);
void cmd_resolution(void);
void cmd_stepper(void);                                             // STEPPER and TMC22xx: the PicoMite's (stepper.c, made by
void cmd_TMC22xx(void);                                             // tools/port_stepper.py)
void fun_tilemap(void);
void cmd_ray(void);
void cmd_star(void);
void cmd_slew(void);
void cmd_locate(void);
void cmd_flash(void);
void cmd_ram(void);
void cmd_cc(void);
void cmd_sql(void);
void cmd_web(void);                                // WEB ...: the PicoMite's network (Src/net/picomite/WiFi.c)
void cmd_web_threads(void);                        // WEB, run with the network the thread's (Src/net/WebMite_cmm2.c)
void cmd_user(void);                               // USER ...: the user's own module (User.c)
void cmd_nn(void);                                 // NN ...: neural networks, A:/nn/nn.mod (User.c)
void cmd_git(void);                                // GIT ...: GitHub, A:/git/git.mod (User.c, docs/Git_Plan.md)
void cmd_thread(void);                             // THREAD ...: threads for a BASIC program (Thread.c)
void cmd_bluetooth(void);                          // BLUETOOTH ...: the PicoMite's Bluetooth host (Src/net/bt/picomite/BTAudio.c)
void cmd_bluetooth_threads(void);                  // BLUETOOTH, run with Bluetooth the thread's (Src/net/WebMite_cmm2.c)
void cmd_do(void);
void cmd_else(void);
void cmd_end(void);
void cmd_endfun(void);
void cmd_endsub(void);
void cmd_error(void);
void cmd_exit(void);
void cmd_exitfor(void);
void cmd_for(void);
void cmd_subfun(void);
void cmd_gosub(void);
void cmd_goto(void);
void cmd_if(void);
void cmd_inc(void);
void cmd_input(void);
void cmd_let(void);
void cmd_lineinput(void);
void cmd_list(void);
void cmd_listfiles(void);
void cmd_loop(void);
void cmd_new(void);
void cmd_next(void);
void cmd_null(void);
void cmd_on(void);
void cmd_print(void);
void cmd_read(void);
void cmd_restore(void);
void cmd_return(void);
void cmd_run(void);
void cmd_trace(void);
void cmd_const(void);
void cmd_type(void);
void cmd_endtype(void);
void fun_GPS(void);
void cmd_struct(void);
void cmd_arrayset(void);
void cmd_arrayadd(void);
void cmd_arrayinsert(void);
void cmd_arrayslice(void);
void fun_struct(void);
void cmd_select(void);
void cmd_case(void);
void cmd_mid(void);
void cmd_lmid(void);
void cmd_bitbyteflag(void);
void cmd_flags(void);
void fun_bitbyteflag(void);
void cmd_sync(void);
void fun_linputstr(void);
void cmd_execute(void);
void cmd_call(void);
void cmd_debug(void);
void cmd_help(void);
void cmd_text(void);
void cmd_pixel(void);
void cmd_circle(void);
void cmd_line(void);
void cmd_box(void);
void cmd_rbox(void);
void cmd_polygon(void);
void cmd_triangle(void);
void cmd_blit(void);
void fun_pixel(void);
void cmd_page(void);
void cmd_clut(void);
void cmd_cls(void);
void cmd_font(void);
void cmd_colour(void);
void cmd_bezier(void);
void cmd_fill(void);
void cmd_arc(void);
void cmd_image(void);
void cmd_framebuffer(void);
void cmd_3D(void);
void cmd_setpin(void);
void cmd_pulse(void);
void cmd_backlight(void);
void cmd_ctrlval(void);
void cmd_GUIpage(char *p);
void cmd_i2c(void);
void cmd_math(void);
void cmd_autosave(void);
void cmd_option(void);
void cmd_pause(void);
void cmd_timer(void);
void cmd_date(void);
void cmd_time(void);
void cmd_ireturn(void);
void cmd_poke(void);
void cmd_settick(void);
void cmd_watchdog(void);
void cmd_cpu(void);
void cmd_mode(void);
void cmd_cfunction(void);
void cmd_longString(void);
void cmd_Controller(void);
void cmd_sort(void);
void cmd_uSec(void);
void cmd_newedit(void);
void cmd_guiMX170(void);
void cmd_gui(void);
void cmd_JumpToBootloader(void);
void cmd_pin(void);
void cmd_port(void);
void cmd_ir(void);
void cmd_dht22(void);
void cmd_bitbang(void);
void cmd_load(void);
void cmd_mkdir(void);
void cmd_rmdir(void);
void cmd_chdir(void);
void cmd_kill(void);
void cmd_seek(void);
void cmd_copy(void);
void cmd_save(void);
void cmd_fm(void);
void cmd_name(void);
void cmd_can(void);
//
void fun_port(void);
void fun_pin(void);
void fun_3D(void);
void fun_distance(void);
void fun_pulsin(void);
void fun_cwd(void);
void fun_dir(void);
void fun_rgb(void);
void fun_mmhres(void);
void fun_mmvres(void);
void fun_mmcharwidth(void);
void fun_mmcharheight(void);
void fun_mmhpos(void);
void fun_mmvpos(void);
void fun_clut(void);
void fun_getscanline(void);
void fun_at(void);
void fun_abs(void);
void fun_asc(void);
void fun_atn(void);
void fun_atan2(void);
void fun_base(void);
void fun_chr(void);
void fun_cint(void);
void fun_cos(void);
void fun_deg(void);
void fun_errno(void);
void fun_errmsg(void);
void fun_exp(void);
void fun_fix(void);
void fun_hex(void);
void fun_inkey(void);
void fun_instr(void);
void fun_int(void);
void fun_len(void);
void fun_log(void);
void fun_mid(void);
void fun_oct(void);
void fun_pi(void);
void fun_pos(void);
void fun_rad(void);
void fun_rnd(void);
void fun_sgn(void);
void fun_sin(void);
void fun_space(void);
void fun_sqr(void);
void fun_str(void);
void fun_string(void);
void fun_tab(void);
void fun_tan(void);
void fun_schange(void);
void fun_val(void);
void fun_eval(void);
void fun_version(void);
void fun_asin(void);
void fun_acos(void);
void fun_field(void);
void fun_max_min(void);
void fun_bin2str(void);
void fun_str2bin(void);
void fun_dummy(void);
void fun_test(void);
void fun_cmdline(void);
void fun_bound(void);
void fun_ternary(void);
void fun_call(void);
void fun_port(void);
void fun_pin(void);
void fun_3D(void);
void fun_distance(void);
void fun_pulsin(void);
void fun_msgbox(void);
void fun_ctrlval(void);
void fun_mmhpos(void);
void fun_mmvpos(void);
void fun_touch(void);
void fun_sql(void);
void fun_user(void);
void fun_click(void);
void fun_math(void);
void fun_timer(void);
void fun_date(void);
void fun_time(void);
void fun_device(void);
void fun_keydown(void);
void fun_peek(void);
void fun_restart(void);
void fun_day(void);
void fun_info(void);
void fun_json(void);
void fun_LLen(void);
void fun_LGetByte(void);
void fun_LGetStr(void);
void fun_LCompare(void);
void fun_LInstr(void);
void fun_epoch(void);
void fun_datetime(void);
void fun_nunchuck(void);
void fun_classic(void);
void fun_uSec(void);
void fun_format(void);
void fun_mouse(void);
void fun_tilde(void);
void fun_baudrate(void);
void fun_mmOW(void);
void fun_ds18b20(void);
void fun_eof(void);
void fun_loc(void);
void fun_lof(void);
void fun_eofloclof(void);                          // EOF( LOC( LOF(: one token (SerialFileIO.c)
void fun_inputstr(void);
void fun_spi(void);
void fun_spi2(void);
void fun_sprite(void);
void fun_trim(void);
//
void op_invalid(void);
void op_exp(void);
void op_mul(void);
void op_div(void);
void op_divint(void);
void op_add(void);
void op_subtract(void);
void op_mod(void);
void op_ne(void);
void op_gte(void);
void op_lte(void);
void op_lt(void);
void op_gt(void);
void op_equal(void);
void op_and(void);
void op_or(void);
void op_xor(void);
void op_not(void);
void op_shiftleft(void);
void op_shiftright(void);
void op_shiftright_unsigned(void);
void op_inv(void);

#endif




/**********************************************************************************
 All command tokens tokens (eg, PRINT, FOR, etc) should be inserted in this table
**********************************************************************************/
#ifdef INCLUDE_COMMAND_TABLE

	{ "Play",        	T_CMD,				0, cmd_play	    },
	{ "Call",		T_CMD,				0, cmd_call	},
	{ "Clear",		T_CMD,				0, cmd_clear	},
	{ "Erase",		T_CMD,				0, cmd_erase	},      // its own token (it was a substitution to CLEAR VARS, which LIST showed)
	{ "Continue",   T_CMD,              0, cmd_continue	},
	{ "Data",		T_CMD,				0, cmd_null		},
	{ "MMDebug",	T_CMD,				0, cmd_debug	},
	{ "Dim",		T_CMD,				0, cmd_dim		},
	{ "Do",			T_CMD,				0, cmd_do		},

	{ "ElseIf",		T_CMD,				0, cmd_else		},
	{ "Case Else",	T_CMD,				0, cmd_case		},
	{ "Else",		T_CMD,				0, cmd_else		},

	{ "Select Case",T_CMD,				0, cmd_select	},
	{ "End Select",	T_CMD,				0, cmd_null		},
	{ "Case",		T_CMD,				0, cmd_case		},

	{ "End Function", T_CMD,            0, cmd_endfun	},
	{ "End Sub",    T_CMD,              0, cmd_return	},
	{ "EndIf",		T_CMD,				0, cmd_null		},
	{ "End",		T_CMD,				0, cmd_end		},

	{ "Exit For",   T_CMD,				0, cmd_exitfor	},
	{ "Exit Sub",   T_CMD,				0, cmd_return	},
	{ "Exit Function",  T_CMD,          0, cmd_endfun	},
	{ "Exit",		T_CMD,				0, cmd_exit		},

	{ "Error",		T_CMD,				0, cmd_error	},
	{ "For",		T_CMD,				0, cmd_for		},
	{ "Function",   T_CMD,				0, cmd_subfun	},
	{ "GoSub",		T_CMD,				0, cmd_gosub	},
	{ "GoTo",		T_CMD,				0, cmd_goto		},
	{ "Help",		T_CMD,				0, cmd_help		},
	{ "If",			T_CMD,				0, cmd_if		},
	{ "Inc",		T_CMD,				0, cmd_inc		},
	{ "Line Input", T_CMD,				0, cmd_lineinput},
	{ "Input",		T_CMD,				0, cmd_input	},
	{ "Let",		T_CMD,				0, cmd_let		},
	{ "List",		T_CMD,				0, cmd_list		},
	{ "Local",		T_CMD,				0, cmd_dim		},
	{ "Loop",		T_CMD,				0, cmd_loop		},
	{ "New",		T_CMD,				0, cmd_new		},
	{ "Next",		T_CMD,				0, cmd_next		},
	{ "On",			T_CMD,				0, cmd_on		},
	{ "Print",		T_CMD,				0, cmd_print	},
	{ "Read",		T_CMD,				0, cmd_read		},
	{ "Rem",		T_CMD,				0, cmd_null,	},
	{ "Restore",    T_CMD,				0, cmd_restore	},
	{ "Return",		T_CMD,				0, cmd_return,	},
	{ "RUN",		T_CMD,				0, cmd_run		},
    	{ "Static",		T_CMD,				0, cmd_dim		},
	{ "Sub",		T_CMD,				0, cmd_subfun   },
	{ "Trace",		T_CMD,				0, cmd_trace	},
	{ "While",		T_CMD,				0, cmd_do		},
	{ "Const",		T_CMD,				0, cmd_const	},
	{ "MID$(",		T_CMD | T_FUN,		0, cmd_mid      },
	{ "LMid(",		T_CMD | T_FUN,      0, cmd_lmid     },
	{ "Execute",	T_CMD,				0, cmd_execute	},
	{ "Triangle",       T_CMD,                      0, cmd_triangle	},
	{ "Text",           T_CMD,                      0, cmd_text	},
	{ "Pixel",          T_CMD,                      0, cmd_pixel	},
	{ "Circle",         T_CMD,                      0, cmd_circle	},
	{ "Line",           T_CMD,                      0, cmd_line	},
	{ "Box",            T_CMD,                      0, cmd_box	},
	{ "RBox",           T_CMD,                      0, cmd_rbox	},
	{ "CLS",            T_CMD,                      0, cmd_cls	},
	{ "Font",           T_CMD,                      0, cmd_font	},
	{ "Colour",         T_CMD,                      0, cmd_colour	},
	{ "Page",    		T_CMD,                      0, cmd_page	},
	{ "Arc",            T_CMD,                      0, cmd_arc	},
	{ "Polygon",        T_CMD,                  	0, cmd_polygon	},
	{ "Map(",	 		T_CMD | T_FUN,				0, cmd_clut          },
	{ "Map",	 		T_CMD,						0, cmd_clut          },
	{ "Image",	 		T_CMD,						0, cmd_image          },
	{ "Framebuffer",	T_CMD,						0, cmd_framebuffer          },
	{ "Draw3D",         T_CMD,                      0, cmd_3D	},
	{ "Pin(",				T_CMD | T_FUN,		0, cmd_pin      },
	{ "SetPin",				T_CMD,			0, cmd_setpin       },
	{ "Pulse",				T_CMD,			0, cmd_pulse        },
	{ "Port(",				T_CMD | T_FUN,		0, cmd_port	    },
	{ "IR",                 T_CMD,			0, cmd_ir           },
	{ "SYNC",               T_CMD,			0, cmd_sync         },      // SYNC n [,U|M|S]; SYNC waits for the period's end
	{ "Bitbang",            T_CMD,			0, cmd_bitbang      },
	{ "Humid",              T_CMD,			0, cmd_humid        },      // BITBANG DHT22, as the PicoMite spells it
	{ "DHT22",              T_CMD,			0, cmd_humid        },
	{ "WS2812",             T_CMD,			0, cmd_ws2812       },      // BITBANG WS2812
	{ "Bitstream",          T_CMD,			0, cmd_bitstream    },      // BITBANG BITSTREAM
  	{ "CtrlVal(",       T_CMD | T_FUN,              0, cmd_ctrlval    },
	{ "I2C",	T_CMD,		0, cmd_i2c              },
	{ "I2C2",	T_CMD,		0, cmd_i2c_2            },      // (they were substitutions to I2C 2 and I2C 3)
	{ "I2C3",	T_CMD,		0, cmd_i2c_3            },
	{ "Math",		T_CMD,				0, cmd_math		},
	{ "Save",		T_CMD,				0, cmd_save	    },
	{ "Load",		T_CMD,				0, cmd_load	    },
	{ "Mkdir",		T_CMD,				0, cmd_mkdir	},
	{ "Rmdir",		T_CMD,				0, cmd_rmdir	},
	{ "Chdir",		T_CMD,				0, cmd_chdir	},
	{ "Kill",		T_CMD,				0, cmd_kill	    },
	{ "Seek",		T_CMD,				0, cmd_seek     },
	{ "Files",		T_CMD,				0, cmd_listfiles },     // FILES [pattern$] [, sort]: LIST FILES (the PicoMite's name)
	{ "Rename",		T_CMD,				0, cmd_name     },
	{ "Copy",		T_CMD,				0, cmd_copy     },
	{ "DAC",		T_CMD,				0, cmd_DAC		},
	{ "ADC",		T_CMD,				0, cmd_ADC		},
	{ "Turtle",		T_CMD,				0, cmd_turtle		},
	{ "Memory",		T_CMD,				0, cmd_memory	},
	{ "AutoSave",		T_CMD,				0, cmd_autosave	},
	{ "Option",			T_CMD,				0, cmd_option	},
	{ "Pause",			T_CMD,				0, cmd_pause	},
	{ "Date$",			T_CMD | T_FUN,      0, cmd_date		},
	{ "Time$",			T_CMD | T_FUN,      0, cmd_time		},
	{ "IReturn",		T_CMD,				0, cmd_ireturn 	},
	{ "Poke",			T_CMD,				0, cmd_poke		},
	{ "SetTick",		T_CMD,				0, cmd_settick 	},
	{ "WatchDog",		T_CMD,				0, cmd_watchdog	},
	{ "CPU",			T_CMD,				0, cmd_cpu 	},
	{ "Sort",			T_CMD,				0, cmd_sort 	},
   	{ "DefineFont",     T_CMD,				0, cmd_cfunction},
   	{ "End DefineFont", T_CMD,				0, cmd_null 	},
	{ "LongString",		T_CMD,				0, cmd_longString	},
	{ "Mode",			T_CMD,				0, cmd_mode		},
	{ "Controller",		T_CMD,				0, cmd_Controller },
	{ "Timer",			T_CMD | T_FUN,		0, cmd_uSec		},
	{ "Edit",			T_CMD,				0, cmd_newedit },
	{ "Update Firmware",T_CMD,				0, cmd_JumpToBootloader },
	{ "CSub",           T_CMD,              0, cmd_cfunction},
	{ "End CSub",       T_CMD,              0, cmd_null     },
	{ "GUI",            T_CMD,              0, cmd_gui        },
	{ "OneWire",	    T_CMD,		0, cmd_onewire      },
	{ "TEMPR START",    T_CMD,	0, cmd_ds18b20      },
	{ "PWM",	    	T_CMD,				0, cmd_pwm	},
	{ "Servo",	    	T_CMD,				0, cmd_pwm	},
	{ "Open",		    T_CMD,				0, cmd_open		},
	{ "Close",		    T_CMD,				0, cmd_close	},
	{ "SPI",	        T_CMD,				0, cmd_spi	},
	{ "SPI2",	        T_CMD,				0, cmd_spi_2	},
   	{ "Blit",           T_CMD,              0, cmd_blit     },
	{ "XModem",		    T_CMD,				0, cmd_xmodem		},
	{ "ZModem",		    T_CMD,				0, cmd_zmodem		},      // (it was a substitution to XMODEM Z)
	{ "CAN",	        T_CMD,				0, cmd_can	},
	{ "Type",	        T_CMD,				0, cmd_type	},
	{ "End Type",	    T_CMD,				0, cmd_endtype	},
	{ "Var",	    	T_CMD,				0, cmd_var	},                     // VAR SAVE/RESTORE/CLEAR (flash.c: the backup SRAM); its entry in Flash.h was never in this table
	{ "Struct",	    T_CMD,				0, cmd_struct	},
	{ "Array Set",	    T_CMD,				0, cmd_arrayset	},       // the PicoMite's names for MATH SET/ADD/INSERT/SLICE
	{ "Array Add",	    T_CMD,				0, cmd_arrayadd	},
	{ "Array Insert",   T_CMD,				0, cmd_arrayinsert	},
	{ "Array Slice",    T_CMD,				0, cmd_arrayslice	},
	{ "BitByteFlag(",	T_CMD | T_FUN,		0, cmd_bitbyteflag },   // BIT( BYTE( FLAG( = : one token, the selector 1, 2 or 3 first (SubstFold)
	{ "Flags",		    T_CMD,				0, cmd_flags	},      // FLAGS = n (MM.FLAGS reads it)
	{ "ReDim",		    T_CMD,				0, cmd_redim	},      // REDIM [PRESERVE] a(n) [, ...] (at the end: no token moves)
	{ "Bezier",		    T_CMD,				0, cmd_bezier	},      // BEZIER x%(), y%() [, n] [, colour]
	{ "Fill",		    T_CMD,				0, cmd_fill	},      // FILL x, y, colour [, boundary]
	{ "Interrupt",	    T_CMD,				0, cmd_csubinterrupt },   // INTERRUPT sub | 0 | (none): a CSUB's interrupt
	{ "Chain",		    T_CMD,				0, cmd_chain	},      // CHAIN fname$ [, cmdline$]: the globals kept
	{ "Drive",		    T_CMD,				0, cmd_drive	},      // DRIVE "A:" | "C:": the SD card or a USB flash drive
	{ "Library",	    T_CMD,				0, cmd_library	},      // LIBRARY LOAD/SAVE/DELETE/LIST/DISK (Library.c, the PicoMite's)
	{ "Mouse",		    T_CMD,				0, cmd_usbmouse	},      // MOUSE INTERRUPT ENABLE/DISABLE n, MOUSE SET n, x, y [, w] (USBMouse.c)
	{ "Tilemap",	    T_CMD,				0, cmd_tilemap	},      // TILEMAP CREATE/LOAD/ATTR/SET/DRAW/SCROLL/VIEW/DESTROY/CLOSE/SPRITE (TileMap.c)
	{ "Flash",		    T_CMD,				0, cmd_flash	},      // FLASH LOAD IMAGE n, f$ [, O]: an image slot (ImageSlots.c)
	{ "Gamepad",	    T_CMD,				0, cmd_gamepad	},      // GAMEPAD INTERRUPT/MONITOR/CONFIGURE/HAPTIC/COLOUR (USBGamepad.c)
	{ "Randomize",	    T_CMD,				0, cmd_randomize	},  // RANDOMIZE [n]: seeds C's rand(), not RND (the PicoMite's)
	{ "Flush",		    T_CMD,				0, cmd_flush	},      // FLUSH [#]n: a file to the card, a COM port's output sent (the PicoMite's)
	{ "FM",			    T_CMD,				0, cmd_fm		},      // FM: the two-panel file manager (FileManager.c, the PicoMite's)
	{ "Ram",		    T_CMD,				0, cmd_ram		},      // RAM SAVE/LOAD/RUN/CHAIN/LIST/ERASE/FILE LOAD: the RAM slots (ImageSlots.c)
	{ "Sprite",		    T_CMD,				0, cmd_blit		},      // BLIT's handler: it tells the two apart where the PicoMite's differ (sprites.c)
	{ "Ray",		    T_CMD,				0, cmd_ray		},      // the PicoMite's raycaster (Ray.c); RAY( is a fold into SPRITE( (MMBasic.c)
	{ "Star",		    T_CMD,				0, cmd_star		},      // STAR, ASTRO, LOCATION and SLEW: the PicoMite's astronomy (Astro.c)
	{ "Astro",		    T_CMD,				0, cmd_star		},
	{ "Location",	    T_CMD,				0, cmd_locate	},
	{ "Slew",		    T_CMD,				0, cmd_slew		},
	{ "Tile",		    T_CMD,				0, cmd_tile		},      // TILE x, y [, fc] [, bc] [, w] [, h], TILE RESET, TILE HEIGHT h: MODE n,1's tiles (Mono.c)
	{ "Device",		    T_CMD,				0, cmd_device	},      // DEVICE WII|NUNCHUCK|MOUSE|GAMEPAD|HUMID|WS2812|BITSTREAM ...: the PicoMite's prefix (MiscSTM32.c)
	{ "Resolution",	    T_CMD,				0, cmd_resolution },    // RESOLUTION res [, speed]: OPTION PICOMITE HDMI's (PicoMode.c)
	{ "Stepper",	    T_CMD,				0, cmd_stepper	},      // STEPPER ...: the PicoMite's motion control (stepper.c)
	{ "TMC22xx",	    T_CMD,				0, cmd_TMC22xx	},      // TMC22xx ...: TMC2208/2209 drivers set up over their UART
	{ "Keyboard",	    T_CMD,				0, cmd_keyboard	},      // KEYBOARD ON|OFF: the on-screen keyboard (MM_Misc.c, OSK.c)
	{ "CC",			    T_CMD,				0, cmd_cc		},      // CC file$ [, options$]: the C compiler, cc.app (Loader.c)
	{ "SQL",		    T_CMD,				0, cmd_sql		},      // SQL OPEN|CLOSE|EXEC|QUERY|CREATE|INSERT: SQLite, A:/sql/sql.mod (SQL.c)
	{ "WEB",		    T_CMD,				0, cmd_web_threads	},      // WEB CONNECT|SCAN|PING|NTP|TCP|UDP|MQTT|...: the PicoMite's network (docs/Web_Plan.md)
	{ "User",		    T_CMD,				0, cmd_user		},      // USER LOAD|CLOSE, and the user's module's own commands (User.c)
	{ "Bluetooth",	    T_CMD,				0, cmd_bluetooth_threads },     // BLUETOOTH SCAN|CONNECT|DISCONNECT|TEST|STATUS|FORGET: the PicoMite's (docs/Bluetooth_Plan.md)
	{ "Thread",	    T_CMD,				0, cmd_thread	},      // THREAD START|EXIT|YIELD: threads for a BASIC program (docs/Threads_Plan.md)
	{ "NN",		    T_CMD,				0, cmd_nn		},      // NN OPEN|CLOSE, and nn.mod's RUN, INFO, READ, STAT, TIME: neural networks (User.c, apps/nn)
	{ "GIT",	    T_CMD,				0, cmd_git		},      // GIT CLONE|STATUS|PULL|PUSH|LOG|CLOSE: GitHub, A:/git/git.mod (User.c, docs/Git_Plan.md)
	{ "",   0,                  0, cmd_null,    }                   // this dummy entry is always at the end
#endif


/**********************************************************************************
 All other tokens (keywords, functions, operators) should be inserted in this table
**********************************************************************************/
#ifdef INCLUDE_TOKEN_TABLE
	// These 4 operators mustn't be moved
	{ "Not",		T_OPER | T_NBR | T_INT,			3, op_not		},
	{ "INV",			T_OPER | T_NBR | T_INT,			3, op_inv		},
	{ "+",			T_OPER | T_NBR | T_INT | T_STR, 2, op_add		},
	{ "-",			T_OPER | T_NBR | T_INT,		2, op_subtract          },
	//
	{ "^",			T_OPER | T_NBR | T_INT,		0, op_exp		},
	{ "*",			T_OPER | T_NBR | T_INT,		1, op_mul		},
	{ "/",			T_OPER | T_NBR,                 1, op_div		},
	{ "\\",			T_OPER | T_INT,			1, op_divint            },
	{ "MOD",		T_OPER | T_INT,			1, op_mod		},
	{ "<<",			T_OPER | T_INT,                 4, op_shiftleft		},      // this must come before less than (<)
	{ ">>>",		T_OPER | T_INT,                 4, op_shiftright	},      // this must come before greater than (>) and shift right
	{ ">>",			T_OPER | T_INT,                 4, op_shiftright_unsigned	},      // this must come before greater than (>)
	{ "<>",			T_OPER | T_NBR | T_INT | T_STR, 5, op_ne		},      // this must come before less than (<)
	{ ">=",			T_OPER | T_NBR | T_INT | T_STR, 5, op_gte		},      // this must come before greater than (>)
	{ "<=",			T_OPER | T_NBR | T_INT | T_STR, 5, op_lte		},      // this must come before less than (<)
	{ "<",			T_OPER | T_NBR | T_INT | T_STR, 5, op_lt		},
	{ ">",			T_OPER | T_NBR | T_INT | T_STR, 5, op_gt		},
	{ "=",			T_OPER | T_NBR | T_INT | T_STR, 6, op_equal		},
	{ "AND",		T_OPER | T_INT,			7, op_and		},
	{ "OR",			T_OPER | T_INT,			7, op_or		},
	{ "XOR",		T_OPER | T_INT,			7, op_xor		},
	{ "For",		T_NA,				0, op_invalid	},
	{ "Else",		T_NA,				0, op_invalid	},
	{ "GoSub",		T_NA,				0, op_invalid	},
	{ "GoTo",		T_NA,				0, op_invalid	},
	{ "Step",		T_NA,				0, op_invalid	},
	{ "Then",		T_NA,				0, op_invalid	},
	{ "To",			T_NA,				0, op_invalid	},
	{ "Until",		T_NA,				0, op_invalid	},
	{ "While",		T_NA,				0, op_invalid	},
	{ "RGB(",           T_FUN | T_INT,		0, fun_rgb	        },
//	{ "MM.HRes",	    T_FNA | T_INT,		0, fun_mmhres 	    },
//	{ "MM.VRes",	    T_FNA | T_INT,		0, fun_mmvres 	    },
 	{ "Pixel(",	        T_FUN | T_INT,		0, fun_pixel,	    },
 	{ "DRAW3D(",	    T_FUN | T_NBR,		0, fun_3D,	    },
	{ "Map(",	        T_FUN | T_INT,		0, fun_clut,	    },
	{ "Getscanline",	T_FNA | T_INT,		0, fun_getscanline 	    },
	{ "@(",				T_FUN | T_STR,		0, fun_at		},
	{ "Pin(",		T_FUN | T_NBR | T_INT,	0, fun_pin		},
	{ "Port(",		T_FUN | T_INT,		0, fun_port		},
	{ "Distance(",		T_FUN | T_NBR,		0, fun_distance		},
	{ "Pulsin(",		T_FUN | T_INT,		0, fun_pulsin		},
	{ "Cwd$",		T_FNA | T_STR,		0, fun_cwd		},
	{ "Dir$(",		T_FUN | T_STR,		0, fun_dir		},
	{ "ACos(",		T_FUN  | T_NBR, 	    0, fun_acos		},
	{ "Abs(",		T_FUN  | T_NBR | T_INT, 0, fun_abs		},
	{ "Asc(",		T_FUN  | T_INT,			0, fun_asc		},
	{ "ASin(",		T_FUN  | T_NBR,			0, fun_asin		},
	{ "Atn(",		T_FUN  | T_NBR,			0, fun_atn		},
	{ "Atan2(",		T_FUN  | T_NBR,			0, fun_atan2	},
	{ "Base$(",		T_FUN  | T_STR,			0, fun_base		},
	{ "Bound(",		T_FUN  | T_INT,			0, fun_bound	},
	{ "Chr$(",		T_FUN  | T_STR,			0, fun_chr,		},
	{ "Choice(",	T_FUN | T_STR | T_INT | T_NBR,		0, fun_ternary	},
	{ "Cint(",		T_FUN  | T_INT,			0, fun_cint		},
	{ "Cos(",		T_FUN  | T_NBR,			0, fun_cos		},
	{ "Deg(",		T_FUN  | T_NBR,			0, fun_deg		},
	{ "Exp(",		T_FUN  | T_NBR,			0, fun_exp		},
	{ "Fix(",		T_FUN  | T_INT,			0, fun_fix		},
	{ "Field$(",    T_FUN  | T_STR,			0, fun_field    },
	{ "Inkey$",		T_FNA  | T_STR,         0, fun_inkey    },
	{ "Instr(",		T_FUN  | T_INT,			0, fun_instr    },
	{ "Int(",		T_FUN  | T_INT,			0, fun_int		},
	{ "Len(",		T_FUN  | T_INT,			0, fun_len		},
	{ "Log(",		T_FUN  | T_NBR,			0, fun_log		},
	{ "Mid$(",		T_FUN  | T_STR,			0, fun_mid		},
	{ "Pi",			T_FNA  | T_NBR,			0, fun_pi		},
	{ "Pos",		T_FNA  | T_INT,         0, fun_pos		},
	{ "Rad(",		T_FUN  | T_NBR,			0, fun_rad		},
	{ "SChange$(",  T_FUN  | T_STR,			0, fun_schange  },      // LEFT$( RIGHT$( UCASE$( LCASE$(: tokenise writes SCHANGE$(E, R, U or L,
	{ "Rnd(",		T_FUN  | T_NBR,			0, fun_rnd		},      // this must come before Rnd - without bracket
	{ "Rnd",		T_FNA  | T_NBR,			0, fun_rnd		},      // this must come after Rnd(
	{ "Sgn(",		T_FUN  | T_INT,			0, fun_sgn		},
	{ "Sin(",		T_FUN  | T_NBR,			0, fun_sin		},
	{ "Space$(",    T_FUN  | T_STR,			0, fun_space    },
	{ "Sqr(",		T_FUN  | T_NBR,			0, fun_sqr		},
	{ "Str$(",		T_FUN  | T_STR,			0, fun_str		},
	{ "String$(",   T_FUN  | T_STR,			0, fun_string   },
	{ "Tab(",		T_FUN  | T_STR,         0, fun_tab,		},
	{ "Tan(",		T_FUN  | T_NBR,			0, fun_tan		},
	{ "Val(",		T_FUN  | T_NBR | T_INT,	0, fun_val		},
	{ "Eval(",		T_FUN  | T_NBR | T_INT | T_STR,	0, fun_eval		},
	{ "TopBottom(", T_FUN  | T_NBR,			0, fun_max_min  },      // MAX( and MIN(: TOPBOTTOM(A, and TOPBOTTOM(I,
	{ "Bin2str$(",  T_FUN  | T_STR,			0, fun_bin2str  },
	{ "Str2bin(",	T_FUN  | T_NBR | T_INT,	0, fun_str2bin	},
//	{ "MM.CmdLine$",T_FNA  | T_STR,			0, fun_cmdline	},
	{ "Call(",		T_FUN | T_STR | T_INT | T_NBR,		0, fun_call	},
  	{ "MsgBox(",        T_FUN | T_INT,              0, fun_msgbox     },
  	{ "CtrlVal(",       T_FUN | T_NBR | T_STR,      0, fun_ctrlval    },
  	{ "Click(",       T_FUN | T_INT,        0, fun_click  },     // the PicoMite's CLICK( (GUI.c); TOUCH( is fun_touch
	{ "Math(",	    T_FUN | T_NBR | T_INT,		0, fun_math	},
	{ "JSON$(",		T_FUN | T_STR,          0, fun_json		},
	{ "LInStr(",		T_FUN | T_INT,		0, fun_LInstr		},
	{ "LCompare(",		T_FUN | T_INT,		0, fun_LCompare		},
	{ "LLen(",		T_FUN | T_INT,		0, fun_LLen		},
	{ "Nunchuk(",		T_FUN | T_INT,		0, fun_nunchuck		},
	{ "Classic(",		T_FUN | T_INT,		0, fun_classic		},
	{ "LGetByte(",		T_FUN | T_INT,		0, fun_LGetByte		},
	{ "LGetStr$(",		T_FUN | T_STR,		0, fun_LGetStr		},
	{ "As",		T_NA,			0, op_invalid	},
	{ "Date$",	T_FNA | T_STR,		0, fun_date	},
	{ "Day$(",	T_FUN | T_STR,		0, fun_day	},
	{ "Peek(",		T_FUN  | T_INT | T_STR | T_NBR,			0, fun_peek		},
	{ "Time$",	T_FNA | T_STR,		0, fun_time	},
//	{ "MM.Watchdog",T_FNA | T_INT,		0, fun_restart	},
	{ "Epoch(",		T_FUN  | T_INT,			0, fun_epoch		},
	{ "DateTime$(",		T_FUN | T_STR,		0, fun_datetime		},
	{ "MM.Info(",		T_FUN | T_STR | T_INT | T_NBR,		0, fun_info		},
	{ "KeyDown(",    T_FUN | T_INT,		0, fun_keydown	},
	{ "Timer",	T_FNA | T_NBR,		0, fun_uSec	},
	{ "Mouse(",    T_FUN | T_INT,		0, fun_mouse	},
	{ "Format$(",	T_FUN  | T_STR,			0, fun_format	},
	{ "TEMPR(",	T_FUN | T_NBR,	0, fun_ds18b20      },
	{ "Baudrate(",	    T_FUN | T_INT,		0, fun_baudrate 	},
	{ "EofLocLof(",	T_FUN | T_INT,		0, fun_eofloclof	},      // EOF( LOC( LOF(: one token, the selector 1, 2 or 3 first (SubstFold)
	{ "Input$(",            T_FUN | T_STR,		0, fun_inputstr         },
	{ "SPI(",	T_FUN | T_INT,		0, fun_spi,	},
	{ "SPI2(",	T_FUN | T_INT,		0, fun_spi2,	},
	{ "sprite(",	    T_FUN | T_INT | T_NBR,		0, fun_sprite 	},
	{ "~(",	    T_FUN | T_INT | T_NBR | T_STR ,		0, fun_tilde },
	{ "Trim$(",            T_FUN | T_STR,		0, fun_trim        },
	{ "LInput(",           T_FUN | T_INT,		0, fun_linputstr   },      // LINPUT(ls%(), #fnbr, n): n bytes of a file into a LONGSTRING
	{ "GPS(",	    T_FUN | T_NBR | T_INT| T_STR,		0, fun_GPS	},       // its entry in GPS.h was never in this table
	{ "Struct(",	    T_FUN | T_INT,		0, fun_struct	},
	{ "BitByteFlag(",      T_FUN | T_INT,		0, fun_bitbyteflag },      // BIT( BYTE( FLAG(: one token, the selector 1, 2 or 3 first
	{ "Device(",	    T_FUN | T_INT | T_NBR | T_STR, 0, fun_device_fn	},      // DEVICE(MOUSE n, k), DEVICE(GAMEPAD n, k): the PicoMite's (RAW is a string)
	{ "Tilemap(",	    T_FUN | T_INT,		0, fun_tilemap	},      // TILEMAP(TILE|COLLISION|ATTR|VIEWX|VIEWY|COLS|ROWS|SPRITE ...) (TileMap.c)
	{ "Touch(",	    T_FUN | T_INT,		0, fun_touch	},      // the PicoMite's TOUCH(: a USB touch screen, the mouse and GUI CLICK (GUI.c)
	{ "SQL(",	    T_FUN | T_INT | T_NBR | T_STR, 0, fun_sql	},      // SQL(NEXT|FETCH|SELECT|n|...): 0xFC (SQL.c)
	{ "User(",	    T_FUN | T_INT | T_NBR | T_STR, 0, fun_user	},      // USER(...): the user's module's function (User.c): 0xFD; 0xFE
                                                                    // is free (15 Nov 2026: EOF( LOC( LOF( folded for these two)
	{ "",   0,                  0, cmd_null,    }                   // this dummy entry is always at the end
#endif


