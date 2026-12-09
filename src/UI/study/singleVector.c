
#include <curses.h>
#include <study.h>
#include <stdlib.h>
#include <config.h>
#include <ncurses.h>
#include <windows/table.h>
#include <windows/window.h>
#include <UI.h>


struct vectorMetadata{
    int vect;
    int vectorCount;
};
#define Metadata ((struct vectorMetadata*)(((TABLE*)table)->metadata))


int single_vector_quit(__attribute__((unused)) void* table){return -1;}
int single_vector_select(void*table){
    TABLE* Table = (TABLE*) table;
    for(int i = 0 ; i <Metadata->vectorCount; i++){
        Table->table_data[0][i][1] =' ';
    }
    Table->table_data[0][Table->selected_row][1] = 'x';
    Metadata->vect = Table->selected_row;
    return 1;
}
int render_single_vector(void* Table){
    touchwin(wgetparent(((TABLE*)Table)->window));
    wnoutrefresh(wgetparent(((TABLE*)Table)->window));
    render_Table(Table);
    return 1;
}
int single_vector_resize(void*Table){
    touchwin(stdscr); refresh();
    mvwin(wgetparent(((TABLE*)Table)->window),(LINES-((TABLE*)Table)->height)/2, (COLS-((TABLE*)Table)->width)/2);
    mvwin(((TABLE*)Table)->window,(LINES-((TABLE*)Table)->height)/2+1, (COLS-((TABLE*)Table)->width)/2+1);
    wrefresh(((TABLE*)Table)->window);
    return 1;
}
int editSingleVector(int vectorCount, char (*defnNames)[128]){
    struct vectorMetadata meta = {0, vectorCount};
    TABLE vectorTable;

    char headers[1][128] = {"vector"};
    char (*(items[1]))[128];
    items[0]=calloc(vectorCount, sizeof(char[128]));
    char selected[vectorCount];

    for(int i = 0; i< vectorCount; i++){

        sprintf(items[0][i], "[%c] %s", (i==0) ?'x':' ', defnNames[i]);
        selected[i]=1;//maybe change
    }



    int width = 23; 
    int height = min(vectorCount+2, LINES-4);
    WINDOW *vector_window, *table_window;
    vector_window = create_newwin(height+2, width+2, (LINES - height)/2, (COLS - width)/2);
    table_window = derwin(vector_window,height, width, 1, 1);
    

    init_Table(&vectorTable, vectorCount, 1, width, height, &table_window, "Vectors", headers, items, selected);
    vectorTable.metadata = &meta;
    
    wattron(vector_window, COLOR_PAIR(2));
    wbkgd(vector_window, COLOR_PAIR(2));
    box(vector_window, 0, 0);
    wrefresh(vector_window);

     
    bind_keys(vectorKeybinds, render_single_vector, 8)
        {config.keylayout.dkey,config.keylayout.str_dkey,"down", &table_down},
        {config.keylayout.ukey,config.keylayout.str_ukey,"up",   &table_up},
        {-1, " ", " ",NULL},
        {10, "<enter>", "select", &single_vector_select},
        {KEY_RESIZE," ", " ",single_vector_resize},
        {'q', "q / <esc>", "start quiz",&quit},
        {27, "? / <ctrl+/>", "list keybinds",quit}
    };

    run(&vectorTable,vectorKeybinds,false);
    erasewindow(table_window);
    erasewindow(vector_window);
    free(items[0]);
    return meta.vect;
}
