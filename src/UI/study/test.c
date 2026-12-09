//TODO: this doesnt react to KEY_RESIZE


// structure: 
// match section: definitions given a number, match term to definition
// unscramble: given terms in scrambled form, provide unscrambled word
// short multiple choice
// short type
//
#include "flashcards.h"
#include <config.h>
#include <macros.h>
#include <stdlib.h>

#include <study.h>
#include <string.h>

#define _XOPEN_SOURCE 600
#include <ncurses.h>
#include <form.h>
#include <windows/window.h>
#include <UI.h>

#define MIN_LEN 51
#define spacing 5
static void ensureNotEqual(int* a, int numCards, int b, int c, int d){
    while (*a == b || *a==c ||*a==d){
        *a = rand()%numCards;
    }
}
typedef struct _testMetadata{
    bool wasJustBacktick;
    bool wasJustTilde;
    FlashcardSet *flashcard_set;
    int vect;
    int perSect;
    int perPage;
    int numCards;
    int pages;
    char (*headers)[30];
    FIELD **nfield;
    FIELD **rfield;
    FIELD **qfield;
    FIELD **cfield;
    char* num;
    int* order;
    FORM *numbers,*response,*question,*choices;
    WINDOW* mainquiz;
    WINDOW* numberwin, *qstionwin, *formwin, *choicewin;

    bool submitted;
} testMetadata;
#define Metadata ((testMetadata*)metadata)
int test_accent(void* metadata);
int test_tilde(void* metadata);
int test_default(void* defaultparams);
int test_render(void* metadata);
int test_submitted_select(void*metadata);
int test_down(void* metadata);
int test_up(void* metadata);
int test_right(void* metadata);
int test_left(void* metadata);
int test_delete(void* metadata);
int test_leave(void* metadata);

void create_match(testMetadata * metadata){
    for(int i = 0; i < metadata->perSect; i++){
        metadata->nfield[i] = new_field(1, 3, spacing*(i%metadata->perPage), 0, 2, 1);
        metadata->rfield[i] = new_field(1, 1, spacing*(i%metadata->perPage), 1, 0, 1);
        metadata->qfield[i] = new_field(spacing-1, 20, spacing*(i%metadata->perPage), 0, MAX_FLASHCARD_SET_ITEM_SIZE/15, 0);
        metadata->cfield[i] = new_field(spacing, 20, spacing*(i%metadata->perPage), 0, MAX_FLASHCARD_SET_DEFN_SIZE/15, 0);

        set_field_back(metadata->rfield[i], COLOR_PAIR(3) | A_UNDERLINE);
        set_field_back(metadata->qfield[i], COLOR_PAIR(2) | A_BOLD);
        set_field_back(metadata->nfield[i], COLOR_PAIR(2) | A_BOLD);
        set_field_back(metadata->cfield[i], COLOR_PAIR(2));

        field_opts_on(metadata->rfield[i], O_AUTOSKIP);
        field_opts_on(metadata->cfield[i], O_WRAP);
        field_opts_on(metadata->qfield[i], O_WRAP);

        //set_field_type(metadata->rfield[i], TYPE_ALPHA, 0);

        if (i!=0 && i%metadata->perPage==0){
            set_new_page(metadata->rfield[i], TRUE);
            set_new_page(metadata->qfield[i], TRUE);
            set_new_page(metadata->nfield[i], TRUE);
            set_new_page(metadata->cfield[i], TRUE);
            strcpy(metadata->headers[metadata->pages],"Match term to definition");
            metadata->pages++;
        }
    }

    strcpy(metadata->headers[metadata->pages],"Match term to definition");
    (metadata->pages)++;

    for(int page = 0; page < metadata->pages; page++){
        int answers[metadata->perPage];
        int numchoices = metadata->perPage;
        if( page == metadata->pages-1){
            // account for final page being shorter
            numchoices = ((metadata->perSect-1)%metadata->perPage)+1;
        }

        for(int i = 0; i < numchoices; i++){
            answers[i]=i;
        }

        // shuffle answers
        for(int i = 0; i < numchoices; i++){
            int toswap = rand()%numchoices;
            int tmp = answers[i];
            answers[i] = answers[toswap];
            answers[toswap] = tmp;
        }
        metadata->num[0]='a';
        for(int i = 0; i < numchoices; i++){
            char ans[2] = {(char)('a'+answers[i]), 0};
            set_field_buffer(metadata->rfield[page*metadata->perPage+i], 1, ans);
            //TODO: add defns
            set_field_buffer(metadata->cfield[page*metadata->perPage+i], 0, metadata->flashcard_set->cards[metadata->order[page*metadata->perPage+answers[i]]].definition[Metadata->vect]);
            set_field_buffer(metadata->qfield[page*metadata->perPage+i], 0, metadata->flashcard_set->cards[metadata->order[page*metadata->perPage+i]].term);
            set_field_buffer(metadata->nfield[page*metadata->perPage+i], 0, metadata->num);
            metadata->num[0]=metadata->num[0]+1;
        }
    }

}
void create_scramble(testMetadata *metadata){
    metadata->num[0]='a';
    for(int i = 0; i < metadata->perSect; i++){
        char* answerstr = metadata->flashcard_set->cards[metadata->order[metadata->perSect+i]].term;
        char questionstr[MAX_FLASHCARD_SET_ITEM_SIZE];
        strcpy(questionstr, answerstr);

        shufflePreserveGraphemes(questionstr);

        metadata->rfield[metadata->perSect+i] = new_field(1, 20, spacing*(i%metadata->perPage), 1, stringlen(answerstr)/20, 1);
        metadata->qfield[metadata->perSect+i] = new_field(1, 20, spacing*(i%metadata->perPage), 1, stringlen(answerstr)/20, 1);
        metadata->cfield[metadata->perSect+i] = new_field(1, 1, spacing*(i%metadata->perPage), 0, 0, 0); 
        metadata->nfield[metadata->perSect+i] = new_field(1, 3, spacing*(i%metadata->perPage), 0, 0, 0); 
        set_field_back(metadata->rfield[metadata->perSect+i], COLOR_PAIR(3) | A_UNDERLINE);
        set_field_back(metadata->nfield[metadata->perSect+i], COLOR_PAIR(2) | A_BOLD);
        set_field_back(metadata->qfield[metadata->perSect+i], COLOR_PAIR(2) | A_BOLD);
        set_field_back(metadata->cfield[metadata->perSect+i], COLOR_PAIR(2));
        field_opts_off(metadata->cfield[metadata->perSect+i], O_VISIBLE);
        field_opts_off(metadata->rfield[metadata->perSect+i], O_AUTOSKIP);
        set_field_buffer(metadata->rfield[metadata->perSect+i], 1, answerstr);
        set_field_buffer(metadata->qfield[metadata->perSect+i], 0, questionstr);
        set_field_buffer(metadata->nfield[metadata->perSect+i], 0, metadata->num);
        metadata->num[0]=(metadata->num[0]=='z')?'a':metadata->num[0]+1;
        if (i%metadata->perPage==0){
            set_new_page(metadata->rfield[metadata->perSect+i], TRUE);
            set_new_page(metadata->qfield[metadata->perSect+i], TRUE);
            set_new_page(metadata->cfield[metadata->perSect+i], TRUE);
            set_new_page(metadata->nfield[metadata->perSect+i], TRUE);
            strcpy(metadata->headers[metadata->pages],"Unscramble the term");
            (metadata->pages)++;
        }
    }
}
void create_MC(testMetadata *metadata){
    metadata->num[0]='a';
    for(int i = 0; i < metadata->perSect; i++){
        char* term = metadata->flashcard_set->cards[metadata->order[metadata->perSect*2+i]].term; metadata->nfield[2*metadata->perSect+i] = new_field(1, 3, spacing*(i%metadata->perPage), 0, 2, 1);
        metadata->rfield[2*metadata->perSect+i] = new_field(1, 1, spacing*(i%metadata->perPage), 1, 0, 1);
        metadata->qfield[2*metadata->perSect+i] = new_field(1, 15, spacing*(i%metadata->perPage), 0, MAX_FLASHCARD_SET_ITEM_SIZE/15, 0);
#define size 20
        metadata->cfield[2*metadata->perSect+i] = new_field(4, size, spacing*(i%metadata->perPage), 0, 0, 1);
        set_field_back(metadata->rfield[2*metadata->perSect+i], COLOR_PAIR(3) | A_UNDERLINE);
        set_field_back(metadata->qfield[2*metadata->perSect+i], COLOR_PAIR(2) | A_BOLD);
        set_field_back(metadata->nfield[2*metadata->perSect+i], COLOR_PAIR(2) | A_BOLD);
        set_field_back(metadata->cfield[2*metadata->perSect+i], COLOR_PAIR(2));
        field_opts_on(metadata->rfield[2*metadata->perSect+i], O_AUTOSKIP);
        //field_opts_off(metadata->qfield[i], O_EDIT);
        set_field_buffer(metadata->qfield[2*metadata->perSect+i], 0, term);
        set_field_buffer(metadata->nfield[2*metadata->perSect+i], 0, metadata->num);

        //TODO multiple sides
        int op[4] = {metadata->order[metadata->perSect*2+i], rand()%metadata->numCards, rand()%metadata->numCards, rand()%metadata->numCards};
        ensureNotEqual(&op[1], metadata->numCards, op[0], -1, -1);
        ensureNotEqual(&op[2], metadata->numCards, op[0], op[1], -1);
        ensureNotEqual(&op[3], metadata->numCards, op[0], op[1], op[2]);
        int correctans = rand()%4;
        int placeholder=op[0];
        op[0]=op[correctans];
        op[correctans]=placeholder;
        char answer[2]={'a'+correctans,0};
        set_field_buffer(metadata->rfield[2*metadata->perSect+i], 1, answer);

        //set up choices
        char buffer[size*4*2]; //*2 is to account for possible accents
        memset(buffer, ' ', size*4-1);
        int offset = 0;
        for(int j =0; j<4;j++){
            buffer[offset++]='a'+j;
            buffer[offset++]=')';
            offset++;
            int graphenes=0;
            for(int k=0; k-graphenes<size-3;k++){
                char* str =metadata->flashcard_set->cards[op[j]].definition[metadata->vect];
                if(str[k]==0){
                    offset+=size-3+graphenes-k;
                    break;
                }
                if(str[k]==195-256){
                    graphenes++;
                }
                buffer[offset++]=str[k];
            }
        }
        buffer[size*4-1]='\0';

        set_field_buffer(metadata->cfield[2*metadata->perSect+i], 0, buffer);
        set_field_buffer(metadata->cfield[2*metadata->perSect+i], 1, buffer);

        field_buffer(metadata->rfield[2*metadata->perSect+i], 1)[0]='0'+correctans;
        metadata->num[0]=(metadata->num[0]=='z')?'a':metadata->num[0]+1;
        if (i%metadata->perPage==0){
            set_new_page(metadata->rfield[2*metadata->perSect+i], TRUE);
            set_new_page(metadata->qfield[2*metadata->perSect+i], TRUE);
            set_new_page(metadata->nfield[2*metadata->perSect+i], TRUE);
            set_new_page(metadata->cfield[2*metadata->perSect+i], TRUE);
            strcpy(metadata->headers[metadata->pages],"Choose the correct definition");
            (metadata->pages)++;
        }
    }
}
void create_type(testMetadata *metadata){
    metadata->num[0]='a';
    for(int i = 0; i < metadata->perSect; i++){
        char* questionstr = metadata->flashcard_set->cards[metadata->order[3*metadata->perSect+i]].term;
        char* answerstr = metadata->flashcard_set->cards[metadata->order[3*metadata->perSect+i]].definition[metadata->vect];

        metadata->rfield[3*metadata->perSect+i] = new_field(1, 20, spacing*(i%metadata->perPage), 1, 1+stringlen(answerstr)/20, 1);
        metadata->qfield[3*metadata->perSect+i] = new_field(4, 20, spacing*(i%metadata->perPage), 1, stringlen(questionstr)/20, 1);
        metadata->cfield[3*metadata->perSect+i] = new_field(1, 1, spacing*(i%metadata->perPage), 0, 0, 0); 
        metadata->nfield[3*metadata->perSect+i] = new_field(1, 3, spacing*(i%metadata->perPage), 0, 0, 0); 
        set_field_back(metadata->rfield[3*metadata->perSect+i], COLOR_PAIR(3) | A_UNDERLINE);
        set_field_back(metadata->nfield[3*metadata->perSect+i], COLOR_PAIR(2) | A_BOLD);
        set_field_back(metadata->qfield[3*metadata->perSect+i], COLOR_PAIR(2) | A_BOLD);
        set_field_back(metadata->cfield[3*metadata->perSect+i], COLOR_PAIR(2));
        field_opts_off(metadata->cfield[3*metadata->perSect+i], O_VISIBLE);
        field_opts_off(metadata->rfield[3*metadata->perSect+i], O_AUTOSKIP);
        set_field_buffer(metadata->rfield[3*metadata->perSect+i], 1, answerstr);
        set_field_buffer(metadata->qfield[3*metadata->perSect+i], 0, questionstr);
        set_field_buffer(metadata->nfield[3*metadata->perSect+i], 0, metadata->num);
        metadata->num[0]=(metadata->num[0]=='z')?'a':metadata->num[0]+1;
        if (i%metadata->perPage==0){
            set_new_page(metadata->rfield[3*metadata->perSect+i], TRUE);
            set_new_page(metadata->qfield[3*metadata->perSect+i], TRUE);
            set_new_page(metadata->cfield[3*metadata->perSect+i], TRUE);
            set_new_page(metadata->nfield[3*metadata->perSect+i], TRUE);
            strcpy(metadata->headers[metadata->pages],"Type the definition");
            (metadata->pages)++;
        }
    }
}
void create_form(testMetadata *metadata){
    metadata->rfield[4*metadata->perSect] = NULL;
    metadata->qfield[4*metadata->perSect] = NULL;
    metadata->cfield[4*metadata->perSect] = NULL;
    metadata->nfield[4*metadata->perSect] = NULL;


    metadata->response = new_form(metadata->rfield);
    metadata->numbers = new_form(metadata->nfield);
    metadata->question = new_form(metadata->qfield);
    metadata->choices = new_form(metadata->cfield);

    set_form_win(metadata->numbers, metadata->mainquiz);
    set_form_sub(metadata->numbers, metadata->numberwin);
    post_form(metadata->numbers);

    set_form_win(metadata->question, metadata->mainquiz);
    set_form_sub(metadata->question, metadata->qstionwin);
    post_form(metadata->question);

    set_form_win(metadata->response, metadata->mainquiz);
    set_form_sub(metadata->response, metadata->formwin);
    post_form(metadata->response);


    set_form_win(metadata->choices, metadata->mainquiz);
    set_form_sub(metadata->choices, metadata->choicewin);
    post_form(metadata->choices);
}


void test(FlashcardSet *flashcard_set){
    // test will allways be shuffled and multivector, no settings menu needed
    int order[flashcard_set->num_items];

#ifdef _WIN32
    if(!getConfirmation("Hello! This study mode is currently incomplete on windows. Continue anyway?", NULL, "Returning.")){
        return;
    }
#endif
    


    //no cards match criteria
    int numCards = getOrder(flashcard_set, order, 1, 0);
    if(numCards<8){
        showmsg("not enough cards. Test mode requires at least 8");
        return;
    }

    int vect = editSingleVector(flashcard_set->num_columns-1, flashcard_set->defnNames);

    WINDOW* mainquiz = create_newwin( LINES-2, 52, 1, (COLS-50)/2);
    wbkgd(mainquiz, COLOR_PAIR(2));
    box(mainquiz, 0, 0);

    WINDOW* numberwin = derwin(mainquiz, LINES-4, 3,  1, 2);
    WINDOW* qstionwin = derwin(mainquiz, LINES-4, 21, 1, 5);
    WINDOW* formwin =   derwin(mainquiz, LINES-4, 25, 1, 26);
    WINDOW* choicewin = derwin(mainquiz, LINES-4, 20, 1, 29);

    FIELD *nfield[numCards+2]; //numbers
    FIELD *rfield[numCards+2]; //response
    FIELD *qfield[numCards+2]; //question
    FIELD *cfield[numCards+2]; //answer choices
                               
    char num[3] = "a.";
    int perSect = numCards/4;
    int perPage = min(min((LINES-4)/spacing,26),perSect);
    char headers[4*((perSect+perPage-1)/perPage)][30];

    //for accents
    bool wasJustBacktick = false;
    bool wasJustTilde = false;
    bool submitted = 0;
    testMetadata metadata = {wasJustBacktick, wasJustTilde, flashcard_set, vect, perSect, perPage, numCards, 0, headers, nfield, rfield, qfield, cfield, num, order, NULL, NULL, NULL, NULL, mainquiz, numberwin, qstionwin, formwin, choicewin, submitted};


    keypad(mainquiz, TRUE);


    for(int i = 0; i<numCards+2; i++){
        nfield[i]=NULL;rfield[i]=NULL;qfield[i]=NULL;cfield[i]=NULL;
    }

    curs_set(1);

    bind_keys(test_keybinds, test_render, 11)
        {'`', "`", "'`[aeiou]'->[áéíóú]", test_accent},
        {'~', "~", "'~n'->'ñ'", test_tilde},
        {KEY_BACKSPACE, " ", "", test_delete},
        {258, "arrow down", "down", test_down},
        {259, "arrow up", "up", test_up},
        {261, "arrow right", "right", test_right},
        {260, "arrow left", "left", test_left},
        {27, "<esc>", "exit test", test_leave},
        {-1, "ctrl+/", "view keybinds", NULL},
        {KEY_DEFAULT, "", "", test_default}
    };
    bind_keys(test_keybinds_post_submit, test_render, 11)
        {258, "arrow down", "down", test_down},
        {259, "arrow up", "up", test_up},
        {261, "arrow right", "right", test_right},
        {260, "arrow left", "left", test_left},
        {-1, "", "", NULL},
        {10, "<enter>", "view correct answer", test_submitted_select},
        {-1, "", "", NULL},
        {27, "<esc>", "exit test", test_leave},
        {-1, "ctrl+/", "view keybinds", NULL}
    };


    
    create_match(&metadata);
    create_scramble(&metadata);
    create_MC(&metadata);
    create_type(&metadata);
    create_form(&metadata);


    printHeader(mainquiz, headers[0]);
    

    //int basefield=0;

    wmove(mainquiz, 1,27);
    wrefresh(mainquiz);
    
    if(run(&metadata, test_keybinds, true)==2){
        run(&metadata, test_keybinds_post_submit, true);
    }
    return;
}
int test_render(void* metadata){
    touchwin(Metadata->mainquiz);
    touchwin(Metadata->numberwin);
    touchwin(Metadata->qstionwin);
    touchwin(Metadata->formwin);
    touchwin(Metadata->choicewin);
    wrefresh(Metadata->mainquiz);
    return 1;
}
int test_submitted_select(void*metadata){
    if(field_index(current_field(Metadata->response))/Metadata->perSect==2){
        FIELD*tmp = current_field(Metadata->choices);

        int currentIndex = field_index(current_field(Metadata->response));
        char current = field_buffer(current_field(Metadata->response), 0)[0];
        if(current != ' '){
            unfocus_current_field(Metadata->choices);
            set_field_buffer(form_fields(Metadata->choices)[currentIndex], 0, field_buffer(form_fields(Metadata->choices)[currentIndex], 1));
            set_current_field(Metadata->choices, tmp);
        }
    }
    if(strcmp(trim_whitespaces(field_buffer(current_field(Metadata->response), 1)), trim_whitespaces(field_buffer(current_field(Metadata->response), 0)))){
        set_field_fore(current_field(Metadata->response), A_ITALIC);
    }
    set_field_buffer(current_field(Metadata->response),0,field_buffer(current_field(Metadata->response), 1));
    return 1;
}
int test_down(void* metadata){
    /* Go to next field */
    form_driver(Metadata->response, REQ_NEXT_FIELD);
    // /* Go to the end of the present buffer */
    if((field_index(current_field(Metadata->response))%Metadata->perSect)%Metadata->perPage==0){ //new page
        if(form_page(Metadata->numbers)+1>=Metadata->pages){//end
            curs_set(0);
            if(Metadata->submitted&&getConfirmation("Return to menu?", NULL, NULL)){
                return test_leave(metadata);
            }
            else if(!Metadata->submitted&&getConfirmation("Submit test?", NULL, NULL)){
                test_render(metadata);
                Metadata->submitted = 1;
                int score = 0;
                for(int i = 0 ; i < 4*Metadata->perSect;i++){
                    if(strcmp(field_buffer(Metadata->rfield[i],1),field_buffer(Metadata->rfield[i], 0))==0){
                        score++;
                        set_field_fore(Metadata->rfield[i], COLOR_PAIR(9));
                    }
                    else{
                        set_field_fore(Metadata->rfield[i], COLOR_PAIR(10));
                    }
                    field_opts_off(Metadata->rfield[i], O_EDIT);
                }
                char scoreMsg[72];
                sprintf(scoreMsg, "You scored a %d/%d. Press enter to reveal correct answers.", score, 4*Metadata->perSect); 
                showmsg(scoreMsg);
                curs_set(1);
                {
                    form_driver(Metadata->numbers, REQ_NEXT_PAGE);
                    form_driver(Metadata->question, REQ_NEXT_PAGE);
                    form_driver(Metadata->response, REQ_NEXT_PAGE);
                    form_driver(Metadata->choices, REQ_NEXT_PAGE);
                }
                {   //if choices is not visible on this page, put response on top. this is for typed responses.
                    if (!(field_opts(current_field(Metadata->choices))&O_VISIBLE)){form_driver(Metadata->response, REQ_PREV_PAGE);form_driver(Metadata->response, REQ_NEXT_PAGE);}
                }

                int i = form_page(Metadata->numbers);
                box(Metadata->mainquiz,0,0);
                printHeader(Metadata->mainquiz, Metadata->headers[i]);

                wmove(Metadata->mainquiz, 1,27);
                return 2;
            }
            curs_set(1);
        }
        form_driver(Metadata->numbers, REQ_NEXT_PAGE);
        form_driver(Metadata->question, REQ_NEXT_PAGE);
        form_driver(Metadata->response, REQ_NEXT_PAGE);
        form_driver(Metadata->choices, REQ_NEXT_PAGE);
        if (!(field_opts(current_field(Metadata->choices))&O_VISIBLE)){
            form_driver(Metadata->response, REQ_PREV_PAGE);
            form_driver(Metadata->response, REQ_NEXT_PAGE);
        }
        {
            int i = form_page(Metadata->numbers);
            box(Metadata->mainquiz,0,0);
            printHeader(Metadata->mainquiz, Metadata->headers[i]);

        }
        wmove(Metadata->mainquiz, 1,27);
    }
    Metadata->wasJustBacktick = false;
    Metadata->wasJustTilde = false;
    return 1;
}
int test_up(void* metadata){
    if( (field_index(current_field(Metadata->response))%Metadata->perSect)%Metadata->perPage==0){
        if(field_index(current_field(Metadata->response))==0){
            return 1;
        }
        form_driver(Metadata->numbers, REQ_PREV_PAGE);
        form_driver(Metadata->question, REQ_PREV_PAGE);
        form_driver(Metadata->response, REQ_PREV_PAGE);
        form_driver(Metadata->choices, REQ_PREV_PAGE);
        if (!(field_opts(current_field(Metadata->choices))&O_VISIBLE)){ //put response ahead of choices if choices is invisible
            form_driver(Metadata->response, REQ_PREV_PAGE);
            form_driver(Metadata->response, REQ_NEXT_PAGE);
        }
        {
            int i = form_page(Metadata->numbers);
            box(Metadata->mainquiz,0,0);
            printHeader(Metadata->mainquiz, Metadata->headers[i]);

        }
        wmove(Metadata->mainquiz, 1,27);
    }
    /* Go to previous field */
    form_driver(Metadata->response, REQ_PREV_FIELD);
    Metadata->wasJustBacktick = false;
    Metadata->wasJustTilde = false;
    return 1;
}
int test_right(void* metadata){
    form_driver(Metadata->response,REQ_NEXT_CHAR);
    Metadata->wasJustBacktick = false;
    Metadata->wasJustTilde = false;
    return 1;
}
int test_left(void* metadata){
    form_driver(Metadata->response,REQ_PREV_CHAR);
    Metadata->wasJustBacktick = false;
    Metadata->wasJustTilde = false;
    return 1;
}
int test_delete(void* metadata){
    if((field_opts(current_field(Metadata->response))&O_AUTOSKIP)){ // if a multiple choice / match question
        if(field_index(current_field(Metadata->response))/Metadata->perSect==0){ //ensure limited to letters
            FIELD*tmp = current_field(Metadata->question);
            int currentIndex = field_index(current_field(Metadata->response));
            char current = field_buffer(current_field(Metadata->response), 0)[0];
            int offset = currentIndex%Metadata->perPage; //since this is the first section, we dont need to worry about sections
            if(current != ' '){
                unfocus_current_field(Metadata->question);
                set_field_fore(Metadata->qfield[currentIndex-offset+(current-'a')],COLOR_PAIR(2));
                set_current_field(Metadata->question, tmp);
                form_driver(Metadata->response, REQ_DEL_CHAR);
            }
            else{
                form_driver(Metadata->response, REQ_PREV_FIELD);
            }
        }
        else if(field_index(current_field(Metadata->response))/Metadata->perSect==2){
            FIELD*tmp = current_field(Metadata->choices);

            int currentIndex = field_index(current_field(Metadata->response));
            char current = field_buffer(current_field(Metadata->response), 0)[0];
            if(current != ' '){
                unfocus_current_field(Metadata->choices);
                set_field_buffer(form_fields(Metadata->choices)[currentIndex], 0, field_buffer(form_fields(Metadata->choices)[currentIndex], 1));
                set_current_field(Metadata->choices, tmp);
                form_driver(Metadata->response, REQ_CLR_FIELD);
            }
            else{
                form_driver(Metadata->response, REQ_PREV_FIELD);
            }

            //restore focus
        }
        return 1;
    }
    form_driver(Metadata->response, REQ_DEL_PREV);
    Metadata->wasJustBacktick = false;
    Metadata->wasJustTilde = false;
    return 1;
}
int test_leave(void* metadata){
    unpost_form(Metadata->question);
    unpost_form(Metadata->response);
    unpost_form(Metadata->choices);
    unpost_form(Metadata->numbers);
    free_form(Metadata->question);
    free_form(Metadata->response);
    free_form(Metadata->choices);
    free_form(Metadata->numbers);
    for(int i = 0; i < Metadata->perSect*4; i++){
        if(Metadata->rfield[i]!=NULL){
            free_field(Metadata->rfield[i]);
            free_field(Metadata->qfield[i]);
            free_field(Metadata->cfield[i]);
            free_field(Metadata->nfield[i]);
        }
    }
    erasewindow(Metadata->formwin);
    erasewindow(Metadata->choicewin);
    erasewindow(Metadata->qstionwin);
    erasewindow(Metadata->numberwin);
    erasewindow(Metadata->mainquiz);
    curs_set(0);
    refresh();

    return -1;
}
int test_accent(void* metadata){
    /* for accents*/
    if(config.autoaccent>0&&!(field_opts(current_field(Metadata->response))&O_AUTOSKIP)){
        Metadata->wasJustTilde=false; 
        /* double backtick should cancel accent*/
        if(!Metadata->wasJustBacktick){
            Metadata->wasJustBacktick= true;
            form_driver(Metadata->response, '`');
        }
        else{
            Metadata->wasJustBacktick= false;
        }
        return 1;
    }
    else{
        return test_default(&(defaultKeybindParameters){'`',metadata});
    }
}
int test_tilde(void* metadata){
    if(config.autoaccent>0&&!(field_opts(current_field(Metadata->response))&O_AUTOSKIP)){
        Metadata->wasJustBacktick=false;
        /* double tilde should cancel it*/
        if(!Metadata->wasJustTilde){
            Metadata->wasJustTilde = true;
            form_driver(Metadata->response, '~');
        }
        else{ /* double ~*/
            Metadata->wasJustTilde = false;
        }
        return 1;
    }
    else{
        return test_default(&(defaultKeybindParameters){'~',metadata});
    }
}
int test_default(void* defaultparams){
    void* metadata=((defaultKeybindParameters*)defaultparams)->state;
    int ch = ((defaultKeybindParameters*)defaultparams)->ch|0b100000; //lowercase`
                                                                      
    if((field_opts(current_field(Metadata->response))&O_AUTOSKIP)){ // if a multiple choice / match question
        if(field_index(current_field(Metadata->response))/Metadata->perSect==0 &&'a'<=ch&&ch<'a'+Metadata->perPage){ //ensure limited to letters
            int currentIndex = field_index(current_field(Metadata->response));
            char current = field_buffer(current_field(Metadata->response), 0)[0];
            int offset = currentIndex%Metadata->perPage; //since this is the first section, we dont need to worry about sections
            if(field_fore(Metadata->qfield[currentIndex-offset+(ch-'a')])&A_DIM){//already taken
                return 1;
            }
            //we need to unfocus so it updates
            FIELD*tmp = current_field(Metadata->question);
            unfocus_current_field(Metadata->question);

            if(current != ' '){
                set_field_fore(Metadata->qfield[currentIndex-offset+(current-'a')],COLOR_PAIR(2));
            }
            set_field_fore(Metadata->qfield[currentIndex-offset+(ch-'a')],COLOR_PAIR(2)|A_DIM|A_ITALIC);

            //restore focus
            set_current_field(Metadata->question, tmp);
            form_driver(Metadata->response, ch);
            if((currentIndex+1)%Metadata->perPage==0){
                form_driver(Metadata->numbers, REQ_NEXT_PAGE);
                form_driver(Metadata->question, REQ_NEXT_PAGE);
                form_driver(Metadata->response, REQ_NEXT_PAGE);
                form_driver(Metadata->choices, REQ_NEXT_PAGE);
                if (!(field_opts(current_field(Metadata->choices))&O_VISIBLE)){
                    form_driver(Metadata->response, REQ_PREV_PAGE);
                    form_driver(Metadata->response, REQ_NEXT_PAGE);
                }
                {
                    int i = form_page(Metadata->numbers);
                    box(Metadata->mainquiz,0,0);
                    printHeader(Metadata->mainquiz, Metadata->headers[i]);

                }
                wmove(Metadata->mainquiz, 1,27);
            }
        }
        else if(field_index(current_field(Metadata->response))/Metadata->perSect==2 &&'a'<=ch&&ch<='d'){
            //we need to unfocus so it updates
            FIELD*tmp = current_field(Metadata->choices);
            unfocus_current_field(Metadata->choices);


            int currentIndex = field_index(current_field(Metadata->response));
            char buffer[size*2*4+1];
            strncpy(buffer, field_buffer(form_fields(Metadata->choices)[currentIndex], 1),size*8+1);

            char* new = ((char*)buffer) + graphemeIndex(buffer, size*(ch-'a'));
            int nextind=graphemeIndex(new,size);
            if(nextind!=-1) new[graphemeIndex(new, size)]=0;
            set_field_buffer(form_fields(Metadata->choices)[currentIndex], 0, new);

            //restore focus
            set_current_field(Metadata->choices, tmp);
            form_driver(Metadata->response, ch);
            if((currentIndex+1)%Metadata->perPage==0){
                form_driver(Metadata->numbers, REQ_NEXT_PAGE);
                form_driver(Metadata->question, REQ_NEXT_PAGE);
                form_driver(Metadata->response, REQ_NEXT_PAGE);
                form_driver(Metadata->choices, REQ_NEXT_PAGE);
                if (!(field_opts(current_field(Metadata->choices))&O_VISIBLE)){
                    form_driver(Metadata->response, REQ_PREV_PAGE);
                    form_driver(Metadata->response, REQ_NEXT_PAGE);
                }
                {
                    int i = form_page(Metadata->numbers);
                    box(Metadata->mainquiz,0,0);
                    printHeader(Metadata->mainquiz, Metadata->headers[i]);

                }
                wmove(Metadata->mainquiz, 1,27);
            }
        }
        return 1;
    }
    else{
        if(ch<128){
            if(config.autoaccent>0){
                /*handle accent marks*/
                if(Metadata->wasJustBacktick){
                    switch(ch){
                        case 'a':
                            ch = L'á'; break;
                        case 'e':
                            ch = L'é'; break;
                        case 'i':
                            ch = L'í'; break;
                        case 'o':
                            ch = L'ó'; break;
                        case 'u':
                            ch = L'ú'; break;
                        case 'A':
                            ch = L'Á'; break;
                        case 'E':
                            ch = L'É'; break;
                        case 'I':
                            ch = L'Í'; break;
                        case 'O':
                            ch = L'Ó'; break;
                        case 'U':
                            ch = L'Ú'; break;
                        default:
                            form_driver(Metadata->response, REQ_NEXT_CHAR);
                            break;
                    }
                    form_driver(Metadata->response, REQ_DEL_PREV);
                }
                else if(Metadata->wasJustTilde && ch=='n'){
                    ch = L'ñ';
                    form_driver(Metadata->response, REQ_DEL_PREV);
                }
                else if(Metadata->wasJustTilde && ch=='N'){
                    ch = L'Ñ';
                    form_driver(Metadata->response, REQ_DEL_PREV);
                }
            }
            form_driver_w(Metadata->response, OK, ch);
        }
        Metadata->wasJustBacktick = false;
        Metadata->wasJustTilde = false;
        return 1;

    }
}
