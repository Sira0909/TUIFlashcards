#include "macros.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>

#define _XOPEN_SOURCE 600
#include <ncurses.h>
#include <config.h>

#include <windows/menu.h>
#include <windows/window.h>

#include <UI.h>
#include <flashcards.h>


struct entries{
    int numfiles;
    int numdirs;
    char (*entries)[128]; //actual file paths
    char (*highlight);
};

struct GetListMenuMetadata {
    struct entries entryData;
    char* directory;
    char (*files)[128];// includes files and directories. first [numdirs] are directories, after are files
    void (*call)(char*);
    char* pickedList;
};

#define Metadata ((struct GetListMenuMetadata*)(((MENU*)menu)->metadata))




static char* _getLists(int start_at, char* directory, void (*to_call)(char*));
static int getLists_quit(void* menu);
static int getLists_delete(void* menu);
static int getLists_addlist(void* menu);
static int getLists_createfolder(void* menu);
static int getLists_open(void* menu);
static int getLists_select(void* menu);
static int getLists_move(void* menu);
static int getLists_rename(void* menu);
struct entries getEntries(char* dir);




int get_entries_resize(void*menu){
    touchwin(stdscr); refresh();

    wresize(((MENU*)menu)->window, LINES-5, 34);
    ((MENU*)menu)->height=LINES-8;
    mvwin(((MENU*)menu)->window,3, (COLS-32)/2);


    wrefresh(((MENU*)menu)->window);
    return 1;
}


char* _getLists(int start_at, char* dir, void (*to_call)(char*)){
    struct entries entries = getEntries(dir);
    char (*files)[128] = calloc(entries.numfiles+entries.numdirs, sizeof(char[128])); // visual entries, not actual filenames


    //cutoff .list suffix
    for(int i = 0; i < entries.numfiles+entries.numdirs; i++){
        strcpy(files[i], entries.entries[i]);
        if(strcmp(files[i]+strlen(files[i])-5, ".list")==0){ 
            files[i][strlen(files[i])-5]='\0';
        }
    }

    MENU selectmenu;


    // create window for menu. this menu object is defined globally, see above
    WINDOW* select_menu_window = create_newwin(LINES-5, 34, 3, (COLS - 32)/2);

    // init the menu
    init_Menu(&selectmenu, entries.numfiles+entries.numdirs, 32,LINES-8, &select_menu_window, "select list", entries.highlight, files);

    struct GetListMenuMetadata metadata= {entries, dir, files, to_call, NULL};
    selectmenu.metadata = &metadata;
    wrefresh(selectmenu.window);

    selectmenu.selected = start_at;
    if (selectmenu.selected >= entries.numfiles+entries.numdirs) selectmenu.selected = entries.numfiles+entries.numdirs-1;
    


    bind_keys(selectionkeybinds, render_Menu, 15)
        {config.keylayout.dkey, config.keylayout.str_dkey,"down", &menu_down},
        {config.keylayout.ukey, config.keylayout.str_ukey,"up", &menu_up},
        {10, "<enter>",     "open list", &getLists_open},
        {-1, " ",           " ",NULL},
        {' ',"<space>",     "select list", &getLists_select},
        {'m',"m",           "move selected", &getLists_move},
        {-1, " ",           " ",NULL},
        {'a',"a",           "add list", &getLists_addlist},
        {'d',"d",           "delete list", &getLists_delete},
        {'r',"r",           "rename list", getLists_rename},
        {'f',"f",           "create folder", &getLists_createfolder},
        {27, " ",           " ", &getLists_quit}, //escape
        {'q',"q / <esc>",   "quit", &getLists_quit},
        {KEY_RESIZE, "? / <ctrl+/>",  "list keybinds", &get_entries_resize}
    };
    
    run(&selectmenu, selectionkeybinds,false);

    free(entries.entries);
    free(entries.highlight);
    free(files);

    return metadata.pickedList;
}


struct entries getEntries(char* dir){
    DIR *dp;

    struct dirent *entry;
    struct stat statbuf;

    //get all lists
    int numfiles = 0;
    int numdirs = 0;
    if((dp = opendir(dir)) == NULL) {
        makedir(dir, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
        if((dp = opendir(dir)) == NULL) {
            int error = errno;
            endwin();
            printf("ERROR: Could not open or create flashcard directory, which is %s. error description:%s", dir, strerror(error));
            exit(-1);
        }
    }



    chdir(dir);
    while((entry = readdir(dp)) !=NULL){
        lstat(entry->d_name, &statbuf);
        if(entry->d_name[0]!='.'){
            if(!S_ISDIR(statbuf.st_mode)){
                numfiles++;
            }
            else{
                numdirs++;
            }
        }
    }
    closedir(dp);



    char (*entries)[128] = calloc(numdirs+numfiles, sizeof(char[128]));
    char (*highlight) = calloc(numdirs+numfiles, sizeof(char));


    
    if((dp = opendir(dir)) == NULL) {
        //just in case this suddenly doesnt work
        makedir(dir, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
        if((dp = opendir(dir)) == NULL) {
            int error = errno;
            endwin();
            printf("ERROR: Could not open or create flashcard directory. error description:%s", strerror(error));
            exit(-1);
        }
    }
    chdir(dir);

    // get all the file paths
    int i = 0;
    int j = 0;
    while((entry = readdir(dp)) != NULL){
        lstat(entry->d_name, &statbuf);
        if(entry->d_name[0]!='.'){
            if(!S_ISDIR(statbuf.st_mode)){
                if(i<numfiles){
                    strncpy(entries[numdirs+i], entry->d_name,127);
                    i++;
                }
            }
            else{
                if(j < numdirs){
                    strncpy(entries[j], entry->d_name,127);
                    highlight[j]=1;
                    j++;
                }
            }
        }
    }

    closedir(dp);
    return (struct entries){numfiles, numdirs, entries, highlight};
}

int getLists_quit(void* menu){
        //free(Metadata->entryData.entries);
        erasewindow(((MENU*)menu)->window);
        ((MENU*)menu)->window= NULL;
        return -1;
}
int getLists_delete(void* menu){
    if(Metadata->entryData.numdirs==0 &&Metadata->entryData.numfiles==0){
        showmsg("There is no file or folder to delete! Create one with 'a'");
        return 1;
    }
    wattron(((MENU*)menu)->window, A_BOLD);
    mvwprintw(((MENU*)menu)->window, LINES-7, 1, "Really delete (needs capital Y)?");
    wattroff(((MENU*)menu)->window, A_BOLD);
    wrefresh(((MENU*)menu)->window);
    if (getch()=='Y'){
        char path[PATH_MAX];
        strcpy(path,Metadata->directory);
        strcat(path, "/");
        strcat(path,Metadata->entryData.entries[((MENU*)menu)->selected]);
        int status = remove(path);
        if(status == 0){

            wattron(((MENU*)menu)->window, A_BOLD);
            mvwprintw(((MENU*)menu)->window, LINES-7, 1, "File deleted.");
            wattroff(((MENU*)menu)->window, A_BOLD);


            //TODO: theres gotta be a better way
            getLists_quit(menu);
            Metadata->pickedList = _getLists(((MENU*)menu)->selected,Metadata->directory,Metadata->call);
            return -1;
        }
        else{
            if(((MENU*)menu)->selected<Metadata->entryData.numdirs){
                mvwprintw(((MENU*)menu)->window, LINES-7, 1, "                                ");
                mvwprintw(((MENU*)menu)->window, LINES-7, 1, "Failed to delete. Is it empty?");
            }
            else{
                wattron(((MENU*)menu)->window, A_BOLD);
                mvwprintw(((MENU*)menu)->window, LINES-7, 1, "                                ");
                mvwprintw(((MENU*)menu)->window, LINES-7, 1, "Failed to delete file.");
                mvwprintw(((MENU*)menu)->window, LINES-7, 1, "Failed to delete.(%s)",strerror(status));
                wattroff(((MENU*)menu)->window, A_BOLD);
            }
        }
    }
    wrefresh(((MENU*)menu)->window);
    mvwprintw(((MENU*)menu)->window, LINES-7, 1, "                                ");
    return 1;   
}
int getLists_addlist(void* menu){
    //addlist
    addList(Metadata->directory); 
    //technically quit
    getLists_quit(menu); 
    //rerun with new list. there might be a better way to do this.
    Metadata->pickedList = _getLists(((MENU*)menu)->selected,Metadata->directory,Metadata->call);
    return -1;
}
int getLists_createfolder(void* menu){
    addDir(Metadata->directory);
    getLists_quit(menu); 
    //rerun with new list. there might be a better way to do this.
    Metadata->pickedList = _getLists(((MENU*)menu)->selected,Metadata->directory,Metadata->call);
    return -1;
}
int getLists_open(void* menu){
    if(Metadata->entryData.numdirs==0 &&Metadata->entryData.numfiles==0){
        showmsg("There is no file or folder to select! Create one with 'a'");
        return 1;
    }
        if(((MENU*)menu)->selected<Metadata->entryData.numdirs){ // selecting a directory
            char newdir[PATH_MAX];
            strncpy(newdir, Metadata->directory, PATH_MAX);
            strcat(newdir, Metadata->entryData.entries[((MENU*)menu)->selected]);
            strcat(newdir, "/");
            
            wbkgd(((MENU*)menu)->window, COLOR_PAIR(8));
            werase(((MENU*)menu)->window);
            wrefresh(((MENU*)menu)->window);
            Metadata->pickedList = _getLists(0, newdir,Metadata->call);
            wbkgd(((MENU*)menu)->window, COLOR_PAIR(2));

            if (Metadata->pickedList!=NULL){
                getLists_quit(menu); return -1;
            }
            else{
                chdir(Metadata->directory);
            }
            return 1;
        }
        else if (Metadata->call == NULL){ 
            Metadata->pickedList = Metadata->entryData.entries[((MENU*)menu)->selected]; 
            getLists_quit(menu); return -1;
        }
        else{ //selecting a file
            wbkgd(((MENU*)menu)->window, COLOR_PAIR(8));
            werase(((MENU*)menu)->window);
            wrefresh(((MENU*)menu)->window);
            char list[PATH_MAX];
            strncpy(list,Metadata->directory, PATH_MAX-128);
            strcat(list,"/");
            strncat(list,Metadata->entryData.entries[((MENU*)menu)->selected], 128);
            if(strcmp(list+strlen(list)-5, ".list")){
                if(updateList(list)==1){
                    remove(list);
                    strncat(Metadata->entryData.entries[((MENU*)menu)->selected], ".list", 128);//note that all lists should have a length under 32 because that is the largest size that addList accepts
                }
                else{
                    return -1;
                }
                strcat(list, ".list");
            }
            Metadata->call(list);
            wbkgd(((MENU*)menu)->window, COLOR_PAIR(2));
            return 1;
        }
}
static int getLists_select(void* menu){
    Metadata->entryData.highlight[((MENU*)menu)->selected]^=0x2;
    return 1;
}
static int getLists_move(void* menu){
    char *newLoc= getString("where would you like to move them?", PATH_MAX-128, Metadata->directory);
    render_Menu(menu);
    if(newLoc==NULL || is_all_space(newLoc)){
        showmsg("operation canceled");
        return 1;
    }
    DIR* dir = opendir(newLoc);    
    if(errno==ENOENT){
        if(getConfirmation("That directory does not exist. Create it?", NULL, "Operation canceled")){
            render_Menu(menu);
            if (makedir(newLoc, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH) == -1){ 
                showmsg("failed to create directory. Operation canceled");
                free(newLoc);
                return 1;
            }
            showmsg("directory created successfully");
            //continues to move
        }
        else{
            free(newLoc);
            showmsg("operation canceled");
            return 1;
        }
    }
    else if (errno == ENOTDIR){
        showmsg("There is already a file there! Operation canceled");
        free(newLoc);
        return 1;

    }
    else if (dir){
        closedir(dir);
    }
    else{
        showmsg("an error occured. canceling operation");
        return 1;
    }

    char filename[PATH_MAX];
    strncpy(filename,newLoc,PATH_MAX);
    strncat(filename,"/",PATH_MAX-1);
    for(int i = 0; i < ((MENU*)menu)->numOptions;i++){
        if(((MENU*)menu)->highlighted[i]&0x2){
            filename[strnlen(newLoc, PATH_MAX-1)+1]=0;
            strncat(filename, Metadata->entryData.entries[i], PATH_MAX-1);
            rename(Metadata->entryData.entries[i], filename);
        }
    }

    free(newLoc);
    Metadata->pickedList = _getLists(((MENU*)menu)->selected,Metadata->directory,Metadata->call);
    return -1;
}
static int getLists_rename(void* menu){
    char newfile[PATH_MAX]={0};
    strcpy(newfile, trim_whitespaces(Metadata->directory));

    char* file = getString("new name for this list?", 31, Metadata->files[((MENU*)menu)->selected]);
    if (file == NULL) return 1;
    if(is_all_space(file)){
        free(file);
        return 1;
    }
    
    int create = 0;
 
    for(unsigned int i = 0; i < strnlen(file,31); i++){
        if(file[i]=='/'){
            if(getConfirmation("Did you mean to put this list into a folder?", NULL, "List creation canceled")){
                create = 2;
            }
            else{
                create = 1;
            }
            break;

        }

    }
    if(create==1){return 1;}
    
    if(strlen(file)<6||(strcmp(file+strlen(file)-6,".list")&&strlen(file)+5<PATH_MAX)){
        strcat(file, ".list"); 
    }
    strcat(newfile, trim_whitespaces(file));
    if(create==2){
        for(unsigned int i = strlen(Metadata->directory)+1;i<strnlen(newfile,PATH_MAX);i++){
            if(newfile[i]=='/'){
                newfile[i]='\0';
                if(makedir(newfile,S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH)==-1){showmsg("Failed to create directory");return 1;}
                newfile[i]='/';
            }
        }
    }
    free(file);
    rename(Metadata->entryData.entries[((MENU*)menu)->selected], newfile);
    getLists_quit(menu);
    Metadata->pickedList = _getLists(((MENU*)menu)->selected,Metadata->directory,Metadata->call);

    return -1;
}
#undef Metadata 

char* getLists(void (*to_call)(char*)) {
    return _getLists(0, config.flashcard_dir,to_call);
}
