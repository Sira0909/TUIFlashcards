
#include <curses.h>
#include <macros.h>
#include <flashcards.h>
#include <config.h>

#include <ncurses.h>
#include <windows/window.h>
#include <windows/menu.h>

#include <study.h>
#include <UI.h>







WINDOW* keybindHelp;

int render_main(void* menu){
    touchwin(keybindHelp);
    wnoutrefresh(keybindHelp);
    render_Menu((MENU*)menu);
    return 1;
}

int mainmenu_resize(void*menu){
    touchwin(stdscr); refresh();
    mvwin(((MENU*)menu)->window,(LINES-7)/2, (COLS-20)/2);
    if(keybindHelp!=NULL){
        mvwin(keybindHelp,(LINES-1)/2+8, (COLS-16)/2);
    }
    wrefresh(((MENU*)menu)->window);
    return 1;
}

int mainmenu_select(void * menu);
void mainmenu(void){
    // keybind helper window
    if(config.showKeybindsHelp){
        keybindHelp = create_newwin(3, 18, (LINES-1)/2+8, (COLS-16)/2);
        wattron(keybindHelp, A_BOLD | COLOR_PAIR(5));
        box(keybindHelp, 0,0);
        mvwprintw(keybindHelp, 1, 1, "'?' for keybinds");
        wrefresh(keybindHelp);
    }


    bind_keys(mainkeybinds, render_main, 7)
        {config.keylayout.dkey, config.keylayout.str_dkey,"down", &menu_down},
        {config.keylayout.ukey, config.keylayout.str_ukey,"up", &menu_up},
        {10, "<enter>", "select", &mainmenu_select},
        {27, "", "", &quit},
        {'q', "q / <esc>", "quit", &quit},
        {KEY_RESIZE, "? / <ctrl+/>", "List Keybinds", &mainmenu_resize}
    };


    // create MENU object for main menu (see MENU.c, MENU.h)
    MENU mainmenu;
    

    // list of options
    char items[8][128] = {"Study\0", "\0", "New List\0", "Edit List\0", "\0", "Settings", "Quit\0", "\0"};

    // create window for menu. this menu object is defined globally, see above
    WINDOW* menu_window = create_newwin(9, 22, (LINES - 7)/2, (COLS - 20)/2);

    // init the menu
    init_Menu(&mainmenu, 8, 20, 8, &menu_window, "Let's Study!", NULL, items);

    //this is to allow get_settings to rebind keybinds
    int rerun = 2; 
    while(rerun == 2){
        rerun = run(&mainmenu,mainkeybinds,false);
        if(rerun==2){
            mainkeybinds[1].keycode =config.keylayout.dkey;
            mainkeybinds[2].keycode =config.keylayout.ukey;
        }
    }
    
    
    // clean up
    delwin(menu_window);

}


// select option
int mainmenu_select(void * menu){
    if (keybindHelp != NULL){ // erase keybinds now
        erasewindow(keybindHelp);
        keybindHelp=NULL;
    }
    switch(((MENU*)menu)->selected){
        case 0: // "Study"
            getLists(pickMode);
            break;
        case 2: // "New List"
            addList(config.flashcard_dir);
            break;
        case 3: // "Edit List"
            getLists(editList);
            break;
        case 5:
            get_global_settings();
            return 2;//tells main to rerun run and update keybinds
            break;
        case 6: // "Quit"
            return -1;
            break;
        default:// error, debug info will be printed
            mvwprintw(stdscr, 1,1, "error: accidentally picked %d", ((MENU*)menu)->selected);
            break;
    }
    return 1;
}
