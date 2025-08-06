/*** faggot***/
//featues to expose ???
#define _DEFAULT_SOURCE
#define _BSD_SOURCE
#define _GNU_SOURCE

#include <termios.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>
#include <fcntl.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>


struct termios orig_termios; //save a copy of terminal in og state

void die(const char *s){
    write(STDOUT_FILENO, "\x1b[2J",4);
    write(STDOUT_FILENO, "\x1b[H", 3);

    perror(s);
    exit(1);
}



                                    /**defines **/

#define CTRL_KEY(k) ((k) & 0x1f)
#define KILO_VERSION " GOOGI BABA 1.0 "
#define KILO_TAB_STOP 8 //max length of tab stop is constant now 
#define KILO_QUIT_TIMES 3 

/*Protypes */
void editorMoveCursor (int key) ;
void editorInsertChar (int c );
void editorSave();
void editorSetStatusMessage(const char*fmt, ...);
void editorDelChar ();
void editorInsertChar (int c );
void editorInsertRow(int at, char *s, size_t len);
void editorInsertNewLine();


enum editorKey
{//mapping aroow key
  BACKSPACE = 127,
  ARROW_LEFT = 1000,
  ARROW_RIGHT,
  ARROW_UP,
  ARROW_DOWN,
  DEL_KEY,
  HOME_KEY,
  END_KEY,
  PAGE_UP,
  PAGE_DOWN
};

                                 /*** data ***/
// The typedef lets us refer to the type as erow instead of struct erow.
/*
call erow.size, here you can aaccess it without calling it and renameing the struct/object
*/
typedef struct erow{ //editor row
  int size; 
  int rsize;
  char *chars;
  char *render;
}erow;


//struct acts like gobal varibles
struct editorConfig {
    /// @contains editor struc, to get the size of the terminal
    int cx, cy; //keeping track of the cursor in global state
    int rx; //new horizontal cord varible
    int rowoff; //enable to user toi scroll thru file
    int coloff;
    int screenrows;
    int screencols;
    int numrows;
    char * filename;
    char statusmsg [80];
    time_t statusmsg_time;
    erow *row; //array of e rows now
    int dirtyfuckenbastard; //for if the text typed isnt saved show this 
    struct termios orig_termios;
};
struct editorConfig E;



                                    /*** terminal  ***/

int getCursorPosition(int *rows, int *cols){
    char buf[32];
    unsigned int i = 0;
    if(write(STDOUT_FILENO, "\x1b[6n", 4) != 4) return -1;

    while (i < sizeof(buf) -1){
        if(read (STDIN_FILENO, &buf [i], 1) != 1) break;
        if (buf[i] == 'R') break;
        i++;
    }
    buf[i] = '\0';

    if (buf[0] != '\x1b' || buf[1] != '[') return -1;
    if(sscanf(&buf[2], "%d;%d", rows, cols)!=2) return -1;

    return 0;
}
/**/
int editorReadKey(){
   int nread;
  char c;
  while ((nread = read(STDIN_FILENO, &c, 1)) != 1) {
    if (nread == -1 && errno != EAGAIN) die("read");
  }
  if (c == '\x1b') { //excape key byte
    char seq[3];
    
    if (read(STDIN_FILENO, &seq[0], 1) != 1) return '\x1b';
    if (read(STDIN_FILENO, &seq[1], 1) != 1) return '\x1b';
    if (seq[0] == '[') { // if fist byte is escape check between 1 -9 

      if (seq[1] >= '0' && seq[1] <= '9') {
        if (read(STDIN_FILENO, &seq[2], 1) != 1) return '\x1b';
        if (seq[2] == '~') { //else if the byte us ~ check for each cas
          switch (seq[1]) {
            case '1': return HOME_KEY;
            case '3': return DEL_KEY;
            case '4': return END_KEY;
            case '5': return PAGE_UP;
            case '6': return PAGE_DOWN;
            case '7': return HOME_KEY;
            case '8': return END_KEY;
          }
        }
      } else {
        switch (seq[1]) {
          case 'A': return ARROW_UP;
          case 'B': return ARROW_DOWN;
          case 'C': return ARROW_RIGHT;
          case 'D': return ARROW_LEFT;
          case 'H': return HOME_KEY;
          case 'F': return END_KEY;
        }
      }
    } else if (seq[0] == 'O') {
      switch (seq[1]) {
        case 'H': return HOME_KEY;
        case 'F': return END_KEY;
      }
    }
    return '\x1b';
  } else {
    return c;
  }
}



void disableRawMode (){

    if(tcsetattr(STDIN_FILENO, TCSAFLUSH, &E.orig_termios))
    die("tcsetattr");
}

void enableRawMode() {
   if( tcgetattr(STDIN_FILENO, &E.orig_termios) == -1)die ("tcgetattr");
    atexit(disableRawMode);

    struct termios raw = E.orig_termios;

    raw.c_iflag &= ~(ICRNL | IXON |BRKINT| INPCK | ISTRIP);
    //BRKINT sends SIGINT sig to stop program like c
    //xon turns off software control chars, CRNL
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= ~(CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    // the dash flips the bits so it doesnt echo to the terminal
    // ISIG disables the Ctrl-C & Ctrl-Z signals
    raw.c_cc[VMIN] = 0;
    //min #of bytes needed for input
    raw.c_cc[VTIME] = 1;
    if( tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) die("tcsetattr"); //tcset function applys to the terminal
}




//

void editorProcessKeypress() {
  static int quitTimes = KILO_QUIT_TIMES;

 int c = editorReadKey();
  switch (c) {

  /*to do */
    case '\r': // for backspace
    editorInsertNewLine ();
    break;



    case CTRL_KEY('q'):
    if (E.dirtyfuckenbastard && quitTimes > 0){
      editorSetStatusMessage ("WARNING !!! Yo sneaking golem coming ");
      quitTimes --;
      return;
    }
      write(STDOUT_FILENO, "\x1b[2J", 4);
      write(STDOUT_FILENO, "\x1b[H", 3);
      exit(0);
      break;

      case CTRL_KEY ('s'): //dis is da save editor thing
        editorSave ();
        break;

    case HOME_KEY:
      E.cx = 0;
      break;
    case END_KEY:
      if (E.cy <E.numrows)
        E.cx = E.row [E.cy].size; //brings cursor to end of line now 
      break;

    case BACKSPACE:
    case CTRL_KEY('h'):
    case DEL_KEY:
    /*TO DOOOOOOOOO*/
    if (c == DEL_KEY) editorMoveCursor(ARROW_RIGHT); //move it right then del key
    editorDelChar (); //call function
    break;

      
    case PAGE_UP:
    case PAGE_DOWN:
      {

        if (c == PAGE_UP){
          E.cy = E.rowoff;
        } else if (c == PAGE_DOWN){
          E.cy = E.rowoff + E.screenrows - 1;
          if (E.cy > E.numrows) E.cy = E.numrows;
        }
        int times = E.screenrows;
        while (times--)
          editorMoveCursor(c == PAGE_UP ? ARROW_UP : ARROW_DOWN);
      }
      break;
    case ARROW_UP:
    case ARROW_DOWN:
    case ARROW_LEFT:
    case ARROW_RIGHT:
      editorMoveCursor(c);
      break;

      case CTRL_KEY('l'): //we ignore the terminal refresh and pass escape
      case '\x1b':
      break;

      default: //incase non of these cases go right then defualt and just print out what ever was typed into the row
      editorInsertChar(c);
      break;
  }
  quitTimes = KILO_QUIT_TIMES;
}

int getWindowSize (int *rows, int *cols){
    struct winsize ws;

    //if(ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0){
    if ( ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws)== -1 || ws.ws_col ==0 ){
        if(write(STDOUT_FILENO, "\x1b[999C\x1b[999B", 12) !=12 )return -1;
        return getCursorPosition(rows, cols);

        //ioclt will build nums of rows and colms high on terminal
        //added a error cathc in case cols or row dont work

    } else {
        //else build the colms and rows
        *cols = ws.ws_col;
        *rows = ws.ws_row;
        return 0;
    }
}

                                /*** append buffer***/
/*lol*/
struct  abuf{
    char *b;
    int len;
};
#define ABUF_INIT {NULL, 0}

void abAppend(struct abuf *ab, const char * s, int len){
    char *new =realloc (ab->b, ab->len + len);

    if (new == NULL) return;
    memcpy (&new[ab->len],s , len);
    ab->b = new;
    ab-> len += len; 
}

void abFree (struct abuf *ab){
    free(ab->b);
}


                                  /*** output ***/
//protype for declar
int editorRowCxToRx (erow *row, int cx);
void editorScroll (){
  E.rx = E.cx;

  if(E.cy <E.numrows){
    E.rx = editorRowCxToRx ( &E.row [E.cy], E.cx); //cursor moves prob with tabs
  }
  if (E.cy >= E.rowoff + E.screenrows){
    E.rowoff = E.cy -E.screenrows + 1;
  }
  if (E.rx < E.coloff){
    E.coloff = E.rx;
  }
  if (E.rx >= E.coloff + E.screencols){
    E.coloff = E.rx - E.screencols + 1;
  }
}


void editorDrawStatusBar (struct abuf *ab){
  abAppend(ab, "\x1b[7m", 4);
  char status[80], rstatus[80];
  int len = snprintf(status, sizeof(status), "%.20s - %d lines %s",
    E.filename ? E.filename : "[No Name]", E.numrows, E.dirtyfuckenbastard ? "(modified)" : "");
  int rlen = snprintf(rstatus, sizeof(rstatus), "%d/%d",
    E.cy + 1, E.numrows);
  if (len > E.screencols) len = E.screencols;
  abAppend(ab, status, len);
  while (len < E.screencols) {
    if (E.screencols - len == rlen) {
      abAppend(ab, rstatus, rlen);
      break;
    } else {
      abAppend(ab, " ", 1);
      len++;
    }
  }
  abAppend(ab, "\x1b[m", 3);
  abAppend(ab, "\r\n", 2); //display status help thing
}
//using buffer in the code
//a bunch of shit that makes it center idk how lol

void editorDrawMesssageBar(struct  abuf *ab){
  abAppend (ab, "\x1b[K", 3); // first we cleat esc with k 
  int msglen =strlen(E.statusmsg);
  if (msglen && time(NULL) - E.statusmsg_time < 3) //if no key presssed then show status bar 
    abAppend (ab, E.statusmsg, msglen);
}


void editorDrawRows(struct abuf *ab) {
  int y;
  for (y = 0; y < E.screenrows; y++) {
    int filerow = y + E.rowoff;
    if(filerow >= E.numrows){
      if (E.numrows == 0 && y== E.screenrows/3) {
        char welcome[80];
        int welcomelen = snprintf(welcome, sizeof(welcome),
          "Kilo editor -- version %s", KILO_VERSION);
        if (welcomelen > E.screencols) welcomelen = E.screencols;
        int padding = (E.screencols - welcomelen) / 2;
        if (padding) {
          abAppend(ab, "~", 1);
          padding--;
        }
        while (padding--) abAppend(ab, " ", 1);
        abAppend(ab, welcome, welcomelen);
      } else {
        abAppend(ab, "~", 1);
      }
    } else {
      int len = E.row[filerow].rsize -E.coloff; 
      if (len < 0) len = 0;//filerow displayed at each y pistiuon
      if (len > E.screencols) len = E.screencols;
      abAppend(ab, &E.row[filerow].render[E.coloff], len);
    }
    abAppend(ab, "\x1b[K", 3);
    abAppend(ab, "\r\n", 2);
    }
  }


void editorRefreshScreen(){
  editorScroll();
    struct abuf ab = ABUF_INIT;

    abAppend(&ab, "\x1b[?25l", 6);
   // abAppend(&ab, "\x1b[2J", 4); took this off so it doesnt refresh the eSntire screen, clears line one at a time
    abAppend(&ab, "\x1b[H", 3);

    editorDrawRows(&ab);
    editorDrawStatusBar(&ab);
    editorDrawMesssageBar(&ab);//display help messasge 


    //adding the keeping track of cursor
    char buf[32];
    snprintf(buf, sizeof(buf), "\x1b[%d;%dH" , (E.cy - E.rowoff)+1, E.rx + 1); //switched E.cx to .rx 
    abAppend(&ab, buf, strlen(buf));

    abAppend(&ab, "\x1b[H", 3);
    abAppend(&ab, "\x1b[?25h", 6);

    write(STDOUT_FILENO, ab.b, ab.len);
    abFree(&ab);
}

void editorSetStatusMessage(const char*fmt, ...){
  va_list ap;
  va_start (ap,fmt);
  vsnprintf(E.statusmsg, sizeof(E.statusmsg), fmt,ap);
  va_end (ap);
  E.statusmsg_time = time (NULL);
}
                                  /***  input ***/

char *editorPrompt(char *prompt){
  size_t bufsize = 128;
  char *buf = malloc(bufsize);

  size_t buflen = 0;
  buf[0] = '\0';

  while (1){
    editorSetStatusMessage(prompt, buf);
    editorRefreshScreen();
    
    int c = editorReadKey(); 
    if(c == DEL_KEY || c == CTRL_KEY('h') || c == BACKSPACE){
      if (buflen != 0) buf [--buflen] = '\0';
    }else if (c== '\x1b'){
      editorSetStatusMessage ("");
      free(buf); //user input is stored in buff
      return NULL;
    }else if (c== '\r'){
      if (buflen != 0){
        editorSetStatusMessage ("");
        return buf;
      }
    }else if (!iscntrl(c) && c<128){
      if (buflen == bufsize - 1){
        bufsize *=2;
        buf = realloc(buf, bufsize);
      }
      buf[buflen ++] = c ;
      buf [buflen] = '\0';
    }
  }
}

void editorMoveCursor(int key){
  erow *row = (E.cy >= E.numrows) ? NULL : &E.row[E.cy];

   switch (key) {
    case ARROW_LEFT:
      if (E.cx != 0) {
        E.cx--;
      } else if (E.cy > 0 ){
        E.cy--;
        E.cx = E.row[E.cy].size; //too allow the user to press <-- to the beginning of line
      }
      break;
    case ARROW_RIGHT:
      if (row && E.cx <row ->size) // too not let the user scroll past the end
      {
         E.cx++;
      }else if (row && E.cx == row ->size){
        E.cy++;
        E.cx = 0;
      }
      break;
    case ARROW_UP:
      if (E.cy != 0) {
        E.cy--;
      }
      break;
    case ARROW_DOWN:
      if (E.cy != E.numrows) { //alows ther cursor to go past bottom of file but no more
        E.cy++;
      }
      break;
    }

    row = (E.cy >= E.numrows) ? NULL : &E.row [E.cy];
    int rowlen = row ? row -> size : 0;
    if (E.cx > rowlen)
    {
      E.cx = rowlen;
    }
    
}

                                  /*(init)*/
void initEditor(){
  E.cx = 0; //x cord
  E.cy = 0; //y cord
  E.rx = 0;
  E.rowoff = 0;
  E.coloff =0;
  E.numrows = 0;
  E.row = NULL;
  E.dirtyfuckenbastard = 0;
  E.filename = NULL;
  E.statusmsg[0] = '\0';
  E.statusmsg_time = 0; 

   if (getWindowSize(&E.screenrows, &E.screencols) == -1) die("getWindowSize");
   E.screenrows -= 2;
}
 /*(file i/o)*/

char *editorRowsToString (int *buflen){
  int totalLength = 0;
  int j;
  for (j = 0; j< E.numrows; j++)
    totalLength += E.row[j].size + 1;
  *buflen = totalLength;

  char *buf = malloc (totalLength);
  char *p = buf;
  for(j = 0; j < E.numrows; j++){
    memcpy (p, E.row [j].chars, E.row[j].size);
    p += E.row[j].size;
    *p = '\n';
    p++;
  }

  return buf;

}

void editorUpdateRow(erow * row); //protype declar

 void editorAppendRow (char *s, size_t length){
  E.row = realloc(E.row, sizeof(erow) * (E.numrows +1)); //tell reloc how many bytes we want to allocarte so mulit num of bytes each erow takes of size
  //e row and then mulit by num of rows we want
  int at = E.numrows;
  E.row[at].size = length;
  E.row[at].chars = malloc (length +1);
  memcpy (E.row[at].chars, s, length);
  E.row[at].chars[length] = '\0';
 
  E.row [at].rsize = 0; //for our render for tabs
  E.row [at].render = NULL;
  editorUpdateRow(&E.row[at]);
   E.numrows ++;
   E.dirtyfuckenbastard ++;
}

void editorOpen(char *filename ){ //idk how this works tbh 
  free (E.filename);
  E.filename = strdup (filename); //display file nakme

  FILE *fp = fopen(filename, "r");
  if(!fp) die("fopen");
  
  char *line = NULL;
  size_t linecap = 0;
  ssize_t linelength;
  
  while((linelength = getline(&line, &linecap, fp))!= -1){
    while (linelength > 0 && (line[linelength - 1] == '\n' ||
                           line[linelength - 1] == '\r'))
      linelength--;
  editorInsertRow(E.numrows,line, linelength);
  }
  free(line);
  fclose(fp);
  E.dirtyfuckenbastard = 0; 
}

void editorSave(){
  if (E.filename == NULL){
    E.filename = editorPrompt ("save as: %s ( Press ESC 3 times to cancel)"); // basic save as
    if (E.filename == NULL){
      editorSetStatusMessage("Save aborted ");
      return;
    } 
  }
  //sets file to spec length  ftruncate
  //write da stuff write 
  if (E.filename == NULL) return; // if there is nothing then just go poo

  int len;
  char *buf = editorRowsToString(&len);

  int fd = open (E.filename ,O_RDWR | O_CREAT, 0644); //create newfile using O_CREAT , open/write with O_RDWR , numbers are stand permission used for txt files
  
  if (fd != -1){ //if ftruncate /open return -1 
    if (ftruncate(fd,len) != -1) {
      if (write(fd,buf,len) == len){ // return num of bytes we told to write 
        close (fd); //ensure its closed
        free(buf); //points freed
        E.dirtyfuckenbastard = 0; // 
        editorSetStatusMessage("%d bytes written to disk", len);
        return;
      }
    }
    close(fd);
  }
  free(buf); // else if non ctrl s no work display that it didnt
  editorSetStatusMessage("Can't Save! what the fuck I/O errorL %s", strerror(errno));
}
                              /*(row operations)*/

int editorRowCxToRx (erow *row, int cx){
  int rx =0;
  int j;
  for (j = 0; j< cx; j++){
    if (row->chars[j] == '\t')
    rx += (KILO_TAB_STOP - 1) - (rx % KILO_TAB_STOP);
    rx ++;
  }
  return rx;
}

void editorUpdateRow(erow * row){
  int tabs = 0;
  int j;

  for (j=0;  j<row->size; j++)
    if(row->chars[j] == '\t') tabs ++;

  free(row->render);
  row->render = malloc (row->size + tabs *(KILO_TAB_STOP-1 ) + 1 );

  int idex = 0;
  for (j = 0; j<row->size; j++){
    if(row->chars[j] == '\t'){
      row->render [idex ++] = ' ';
      while (idex % KILO_TAB_STOP != 0) row ->render [idex++] = ' '; // check if the tab is divisible by 8 since tab is max char tab is 8
    }else{
       row->render[idex++] = row ->chars [j];// after for index contains numbers of chars we copied from row to render
    }
  }
  row->render[idex] = '\0';
  row->size = idex;
}

void editorInsertRow(int at, char *s, size_t len) {
  if (at < 0 || at > E.numrows) return;
  E.row = realloc(E.row, sizeof(erow) * (E.numrows + 1));
  memmove(&E.row[at + 1], &E.row[at], sizeof(erow) * (E.numrows - at));
  
 // int at = E.numrows;
  E.row[at].size = len;
  E.row[at].chars = malloc(len + 1);
  memcpy(E.row[at].chars, s, len);
  E.row[at].chars[len] = '\0';
  E.row[at].rsize = 0;
  E.row[at].render = NULL;
  editorUpdateRow(&E.row[at]);
  E.numrows++;
  E.dirtyfuckenbastard++;
}
void editorRowInsertChar (erow *row, int at, int c ){
  if (at < 0 || at > row->size) at = row->size;
  row->chars = realloc (row->chars, row->size + 2);
  memmove (&row->chars[at + 1],  &row->chars[at], row->size -at +1);
  row->size++;
  row->chars[at]= c;
  editorUpdateRow(row);
  E.dirtyfuckenbastard++; //by increment we can see "how dirty" the file really is sexy file
}

void editorFreeRow (erow *row){
  free (row->render);
  free (row -> chars);
}

void editorDelRow (int at){
  if(at <0 || at >= E.numrows)return;
  editorFreeRow(&E.row[at]);
  memmove(&E.row[at], &E.row[at + 1], sizeof(erow) * (E.numrows - at -1));
  E.numrows --;
  E.dirtyfuckenbastard++;
}

void editorRowAppendString (erow *row, char *s, size_t len){
  row->chars = realloc(row->chars, row->size + len + 1); //new row is row->size plus len plus 1 cool
  memcpy (&row->chars[row->size], s, len);
  row->size +=len;
  row->chars [row->size]= '\0';
  editorUpdateRow(row);
  E.dirtyfuckenbastard++;
}
void editorRowDelChar(erow *row, int at ){
  if (at < 0 || at >=row->size) return;
  memmove(&row->chars[at], &row->chars [at + 1], row->size - at); //use memover to overwrite chars that come after it 
  row->size --;
  editorUpdateRow(row);
  E.dirtyfuckenbastard++;
}


/*editor Operations */
void editorDelChar (){
  if (E.cy == E.numrows)return; //if the cursor past the end of the file then nothing to delete 
  if (E.cx == 0 && E.cy == 0 ) return; //same thing here


  erow *row = &E.row[E.cy]; // get erow the cursor is on , and if there is a char to the left of cursor, them 
  if (E.cx > 0){
    editorRowDelChar (row, E.cx -1); // we delete it 
    E.cx--; // then move the cursor to the left on 
  }else {
    E.cx = E.row [E.cy -1].size;
    editorRowAppendString(&E.row[E.cy - 1 ], row->chars, row->size); //now using del with go on previous line
    editorDelRow(E.cy);
    E.cy--;
  }
}

void editorInsertChar (int c ){
  if(E.cy == E.numrows){
    editorInsertRow(E.numrows," ", 0);
  }
  editorRowInsertChar(&E.row [E.cy], E.cx, c );
  E.cx++;
}

void editorInsertNewLine(){
  if(E.cx == 0){
    editorInsertRow(E.cy, " ", 0);
  }else{
    erow *row = &E.row[E.cy];
   editorInsertRow(E.cy + 1, &row->chars[E.cx], row->size - E.cx);
    row = &E.row[E.cy];
    row->size = E.cx;
    row->chars[row->size] = '\0';
    editorUpdateRow(row);
  }
  E.cy++;
  E.cx = 0;
  }
int main(int argc, char *argv[]) {
  enableRawMode();
  initEditor();
  if (argc >=2)
  {
    editorOpen(argv[1]);
  }
   
  editorSetStatusMessage ("HELP: Ctrl-Q = quit | Ctrl-S = save ");

  while (1) {
    editorRefreshScreen();
    editorProcessKeypress();
  }
  return 0;

}

