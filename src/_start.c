#include <locale.h>
#include <string.h>
#include <const.h>
#include <stdio.h>

#ifndef _WIN32
#include <termios.h>
#endif
#include <unistd.h>
#include <ncurses.h>
#include <form.h>

#include <main.h>
#include <config.h>
#include <animation.h>


#include <time.h>
#include <stdlib.h>


CONFIGSTRUCT config;

int main(int argc, char *argv[]){
#ifdef _WIN32
    printf("Warning. Windows compatibility is only partial. Some things may not work perfectly. See [documentation/incompatabilities.md] for specifics. Use Linux (or mac) for better results. Press <enter> to continue anyway");
    getc(stdin);
#endif
    //seed rng
    srand(time(0));

    // process cmd flags
    if(process_flags(argc, argv)==true){
        return 0;
    }
    
    //get config
    int conferrors = get_config_struct(&config);
    if(conferrors>0){
        printf("there are %d errors in your config file. certain values might not be what you want", conferrors);
        getc(stdin);
    }


    init_ncurses();
    init_Animation(config); 


    
    //start 
    mainmenu();

    // clean up
    endwin();
}



bool process_flags(int argc, char *argv[]){
    for(int i = 1; i < argc; i++){
        if(strcmp(argv[i],"--version")==0 || strcmp(argv[i],"-v")==0){
            printf("TUIFlashcards version %s\n", ReleaseVersion);
            return true;
        }
        if(strcmp(argv[i],"--help")==0 || strcmp(argv[i],"-h")==0){
            printf("Usage: \n\t%s [flags]\n\n", argv[0]);
            printf("Flags:\n");
            printf("\t--version, -v\t\tPrint version information\n");
            printf("\t--help, -h   \t\tPrint this help screen\n");
            return true;
        }
    }
    return false;
}

void init_ncurses(void){
    setlocale(LC_ALL, "");
    // init ncurses
    initscr();

    //start color
    start_color();
    scrollok(stdscr,false);



    if (can_change_color()){
        // colorscheme based on tokyonight
        init_color(COLOR_BLACK, 106, 114, 169);
        init_color(COLOR_RED, 1000, 459,498);
        init_color(COLOR_YELLOW, 1000, 780, 467);
        init_color(COLOR_BLUE, 510, 667, 1000);
        init_color(COLOR_WHITE, 510, 545, 722);

    }

    // colors
    init_pair(1, COLOR_WHITE , COLOR_BLUE);     // background:                      yellow on blue
    init_pair(2, COLOR_BLACK , COLOR_WHITE);    // default window:                  black on white
    init_pair(3, COLOR_BLACK , COLOR_RED);      // selection:                       black on red
    init_pair(4, COLOR_YELLOW, COLOR_WHITE);    // starred:                         yellow on white
    init_pair(5, COLOR_YELLOW, COLOR_RED);      // starred selected:                yellow on red
    init_pair(6, COLOR_BLUE, COLOR_WHITE);      // selection:                       white on red
    init_pair(7, COLOR_YELLOW,COLOR_RED);       // error:                           red on white
    init_pair(8, COLOR_WHITE , COLOR_BLUE);     // errased window:                  white on blue
    init_pair(9, COLOR_BLACK , COLOR_GREEN);    // correct:                         black on green
    init_pair(10, COLOR_BLACK , COLOR_RED);     // incorrect:                       black on red
    init_pair(11, COLOR_MAGENTA, COLOR_WHITE);  // multi-select:                    black on red
    init_pair(12, COLOR_MAGENTA, COLOR_RED);    // multi-select selected:           black on red

    // set ncurses modes
    cbreak();//change later
    keypad(stdscr, TRUE);
    noecho();
    curs_set(0);
    set_escdelay(100);

    //allow ctrl+s. Windows doesnt need this
    #ifndef _WIN32
        struct termios term;
        tcgetattr(STDIN_FILENO, &term);
        term.c_lflag &= ~(ICANON | ECHO);
        term.c_cc[VSTOP] = _POSIX_VDISABLE;
        term.c_cc[VSUSP] = _POSIX_VDISABLE;
        tcsetattr(STDIN_FILENO, TCSANOW, &term);
    #endif
    // set background
    bkgd(COLOR_PAIR(1));

    refresh();
}
