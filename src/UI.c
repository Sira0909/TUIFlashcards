#ifndef _WIN32
#include <curses.h>
#include <ncurses.h>
#include <animation.h>
#include <signal.h>
#include <macros.h>
#include <unistd.h>
#include <windows/window.h>
#include <string.h>
#include <UI.h>
#include <poll.h>
#ifdef __linux__
#include <sys/signalfd.h>
#endif
#ifdef __APPLE__
#include <sys/types.h>
#include <sys/time.h>
#include <sys/event.h>
#endif

void list_keybinds(struct _keybind* binds){
    int numBinds = binds[0].keycode;
    WINDOW* helpwindow = create_newwin(numBinds+4, 32, (LINES-numBinds-2)/2, COLS/2 - 15);
    wbkgd(helpwindow, COLOR_PAIR(2));
    wattron(helpwindow, A_BOLD);

    box(helpwindow, 0, 0);


    mvwprintw(helpwindow, 1, 1, "keybinds:");

    for(int i = 1; i<numBinds; i++){
        mvwprintw(helpwindow, 3+i, 1, "%s", binds[i].name);
        
        mvwprintw(helpwindow, 3+i, 31-stringlen(binds[i].desc), "%s", binds[i].desc);
    }

    wrefresh(helpwindow);
    getch();
    erasewindow(helpwindow);

}
int run(void* window, struct _keybind* binds, bool needsQuestionMark){
    int count = binds[0].keycode; //number of keybinds to handle
    int (*render)(void* structure) = binds[0].effect;

    // set up signals from animation.
    sigset_t mask; sigemptyset(&mask);
    sigaddset(&mask,SIGALRM);
    sigprocmask(SIG_BLOCK, &mask, NULL);
#ifdef __linux__
    struct pollfd pfds[2];
    // we want poll to listen for stdin and the signal from animation
    pfds[0].fd = 0; //stdin
    pfds[0].events = POLLIN;
    pfds[1].fd = signalfd(-1, &mask,0);//animation
    pfds[1].events = POLLIN;
#endif
#ifdef __APPLE__
    int queue =  kqueue();
    struct kevent kfds[2];
    EV_SET(kfds,0, EVFILT_READ, EV_ADD | EV_ENABLE, 0, 0, 0);
    EV_SET(kfds+1,SIGALRM, EVFILT_SIGNAL, EV_ADD | EV_ENABLE,0,0,0);
    struct kevent kchangelist[2];
    kevent(queue,kfds, 2, NULL, 0, NULL);
    int nev=0;

#endif
    //to detect terminal window resizing
    int l=LINES;
    int c=COLS;
    
    while(1){
        do{
            if(is_term_resized(l, c)){
                l=LINES;
                c=COLS;
                resize_animation();
                ungetch(KEY_RESIZE);//so that getch has something to read after break
                break;
            }
#ifdef __linux__
            if(pfds[1].revents&POLLIN){ //signaled by animation
                struct signalfd_siginfo ignore;
                read(pfds[1].fd, &ignore, sizeof(ignore));
                updateAnimation(config);
            }
            render(window);
            doupdate();
            poll(pfds,2, 100);
        }
	while(!(pfds[0].revents&POLLIN));
#endif
#ifdef __APPLE__
            if(nev!=0 && kchangelist[0].ident==SIGALRM){ //signaled by animation
                updateAnimation(config);
            }
            render(window);
            doupdate();
            nev = kevent(queue, NULL, 0, kchangelist, 1, NULL);
	}
	while(nev==0 || kchangelist[0].ident != 0);

#endif
        int ch = getch();
	if((!needsQuestionMark && ch == '?') ||ch==31 /* 31 is ctrl+/ */){//comes before so callers can do post-operations
	    list_keybinds(binds);
	}
        int triggered=0;
        for(int i = 1; i<count; i++){
            if(ch == binds[i].keycode){
                triggered=1;
                int ret = binds[i].effect(window);
                if(ret !=1){ // 1 on success and continue. typically, I use 0 for regular quit and 2 for special purposes such as main_menu needing to refresh its keybinds after settings change.
                    return ret;
                }
            }
            if(binds[i].keycode==KEY_DEFAULT && triggered==0){
                int ret = binds[i].effect(&((defaultKeybindParameters){ch,window}));
                if(ret !=1){ // 1 on success and continue. typically, I use 0 for regular quit and 2 for special purposes such as main_menu needing to refresh its keybinds after settings change.
                    return ret;
                }
            }
        }
    }
}
int quit(__attribute__((unused)) void* window){
    return -1;
}
#endif
