// gcc main.c -o game_of_life -lncurses

#include "templates.h"
#include <locale.h>
#include <ncurses.h>

#include <stdlib.h>
#include <string.h>
#include <time.h> // For rand seeding
#include <unistd.h>

#define MIN_SIZE 10
#define MAX_SIZE 50

#define DELAY 200000

int width, height;
// Variabili per la griglia attuale e quella successiva, utilizzata per
// calcolare la prossima generazione senza modificare la griglia attuale Finita
// la generazione, la griglia successiva diventa la griglia attuale
int **grid, **next_grid;

// Variabili globali per la posizione iniziale del cursore
int cursor_x = 0, cursor_y = 0;

// Flag per controllare se il gioco è in esecuzione o in pausa
int is_running = 0;
int is_paused = 0;

// Variabile per salvare lo stato iniziale della griglia
int **initial_state;

// Variabile per tenere traccia del numero di generazioni
unsigned long generation = 0;

// Delay iniziale in microsecondi tra un frame e l'altro
int current_delay = 200000;

typedef enum { LANG_IT, LANG_EN, LANG_ES } Language;
Language current_lang = LANG_IT;

typedef struct {
  const char *gen;
  const char *pop;
  const char *speed;
  const char *pos;
  const char *center;
  const char *custom_grid;
  const char *random_grid; // New
  const char *game_commands;
  const char *edit_mode;
  const char *move_cursor;
  const char *toggle_cell;
  const char *change_speed;
  const char *start_sim;
  const char *in_game;
  const char *pause_play;
  const char *next_frame;
  const char *restart;
  const char *main_menu;
  const char *quit;
  const char *term_size;
  const char *width_prompt;
  const char *height_prompt;
  const char *invalid_size;
  const char *select_lang;
  const char *lang_option_label;
} LocalizedStrings;

LocalizedStrings strings[] = {
    {// IT
     "Generazione",
     "Popolazione",
     "Velocità",
     "Posizione",
     "Centro",
     "Griglia personalizzata",
     "Griglia casuale",
     "COMANDI DI GIOCO:",
     "Modalità Edit:",
     "UP DOWN -> <-: Muovi cursore",
     "SPAZIO: Attiva/Disattiva cella",
     "+/-: Aumenta/Diminuisce velocità",
     "INVIO: Avvia simulazione",
     "DURANTE IL GIOCO:",
     "p: Pausa/Play",
     "n: Prossimo frame (in pausa)",
     "r: Restart",
     "m: Menu principale",
     "q: Esci",
     "Dimensione terminale:",
     "Larghezza griglia (%d-%d): ",
     "Altezza griglia (%d-%d): ",
     "Dimensioni non valide!",
     "Seleziona Lingua / Select Language / Seleccionar Idioma",
     "Lingua: Italiano"},
    {// EN
     "Generation",
     "Population",
     "Speed",
     "Position",
     "Center",
     "Custom Grid",
     "Random Grid",
     "GAME CONTROLS:",
     "Edit Mode:",
     "UP DOWN -> <-: Move cursor",
     "SPACE: Toggle cell",
     "+/-: Increase/Decrease speed",
     "ENTER: Start simulation",
     "IN GAME:",
     "p: Pause/Play",
     "n: Next frame (paused)",
     "r: Restart",
     "m: Main Menu",
     "q: Quit",
     "Terminal size:",
     "Grid width (%d-%d): ",
     "Grid height (%d-%d): ",
     "Invalid dimensions!",
     "Select Language",
     "Language: English"},
    {// ES
     "Generación",
     "Población",
     "Velocidad",
     "Posición",
     "Centro",
     "Patrón personalizado",
     "Patrón aleatorio",
     "CONTROLES DE JUEGO:",
     "Modo Edición:",
     "ARRIBA ABAJO -> <-: Mover cursor",
     "ESPACIO: Activar/Desactivar celda",
     "+/-: Aumentar/Disminuir velocidad",
     "ENTER: Iniciar simulación",
     "DURANTE EL JUEGO:",
     "p: Pausa/Play",
     "n: Siguiente cuadro (pausa)",
     "r: Reiniciar",
     "m: Menú Principal",
     "q: Salir",
     "Tamaño terminal:",
     "Ancho cuadrícula (%d-%d): ",
     "Alto cuadrícula (%d-%d): ",
     "Dimensiones no válidas!",
     "Seleccionar Idioma",
     "Idioma: Español"}};

const char *template_names_tr[][3] = {
    {"Glider", "Glider", "Planeador"},
    {"Toad", "Toad", "Sapo"},
    {"Lightweight Spaceship", "Lightweight Spaceship", "Nave ligera"},
    {"Middleweight Spaceship", "Middleweight Spaceship", "Nave media"},
    {"Heavyweight Spaceship", "Heavyweight Spaceship", "Nave pesada"},
    {"Pulsar", "Pulsar", "Pulsar"},
    {"Penta-decathlon", "Penta-decathlon", "Penta-decatlon"},
    {"Spaceship 25P3H1V0", "Spaceship 25P3H1V0", "Nave 25P3H1V0"},
    {"Glider Gun", "Glider Gun", "Cañón de planeadores"},
    {"Cell", "Cell", "Célula"},
    {"blockedp4-3", "blockedp4-3", "blockedp4-3"}};

void show_menu(void);

// Funzioni di allocazione e liberazione memoria
int **allocate_grid(int rows, int cols) {
  int **grid = (int **)malloc(rows * sizeof(int *));
  for (int i = 0; i < rows; i++) {
    grid[i] = (int *)calloc(cols, sizeof(int));
  }
  return grid;
}

void free_grid(int **grid) {
  for (int i = 0; i < height; i++) {
    free(grid[i]);
  }
  free(grid);
}

// Funzione per contare le celle attive
int count_active_cells() {
  int count = 0;
  for (int i = 0; i < height; i++) {
    for (int j = 0; j < width; j++) {
      if (grid[i][j])
        count++;
    }
  }
  return count;
}

// Funzione per disegnare la griglia
void draw_grid() {

  // Pulisce il terminale
  clear();
  // Calcola la posizione di partenza per centrare la griglia
  int start_y = (LINES - height) / 2;
  int start_x = (COLS - width * 2) / 2;

  int center_x = cursor_x - (width / 2);
  int center_y = (height / 2) - cursor_y;

  // Stampa le informazioni in alto a sinistra
  mvprintw(0, 0, "%s: %lu | %s: %d | %s: %dms | %s: (%d,%d) | %s: (%d,%d)",
           strings[current_lang].gen, generation, strings[current_lang].pop,
           count_active_cells(), strings[current_lang].speed,
           current_delay / 1000, strings[current_lang].pos, cursor_x, cursor_y,
           strings[current_lang].center, center_x, -center_y);

  // Disegna la griglia
  for (int i = 0; i < height; i++) {
    for (int j = 0; j < width; j++) {
      // Se le coordinate corrispondono a quelle del cursore, stampa "X"
      if (!is_running && i == cursor_y && j == cursor_x) {
        mvprintw(start_y + i, start_x + j * 2, "X ");
        // Altrimenti, se la cella è attiva, stampa "O"
      } else if (grid[i][j]) {
        mvprintw(start_y + i, start_x + j * 2, "O ");
        // Altrimenti, stampa due spazi, cella non attiva
      } else {
        mvprintw(start_y + i, start_x + j * 2, "  ");
      }
    }
  }
  refresh();
}

// Funzione per contare i vicini di una cella
int count_neighbors(int y, int x) {
  int count = 0;
  for (int i = -1; i <= 1; i++) {
    for (int j = -1; j <= 1; j++) {
      if (i == 0 && j == 0)
        continue;

      // Per le coordinate che vanno oltre la griglia utilizzo il modulo per
      // calcolare la posizione "opposta"
      int ny = (y + i + height) % height;
      int nx = (x + j + width) % width;

      count += grid[ny][nx];
    }
  }
  return count;
}

// Calcola la prossima generazione
void calculate_next_generation() {
  // Per ogni cella della griglia calcola il numero di vicini
  for (int i = 0; i < height; i++) {
    for (int j = 0; j < width; j++) {
      int neighbors = count_neighbors(i, j);
      // Applica le regole, se la cella è attiva e ha 2 o 3 vicini, rimane
      // attiva
      if (grid[i][j]) {
        next_grid[i][j] = (neighbors == 2 || neighbors == 3);
        // Se la cella è inattiva e ha esattamente 3 vicini, diventa attiva
      } else {
        next_grid[i][j] = (neighbors == 3);
      }
    }
  }

  // Scambia le griglie, imposto la griglia successiva come griglia attuale
  int **temp = grid;
  grid = next_grid;
  next_grid = temp;
}

// Funzione per resettare la griglia impostando tutte le celle a 0
void reset_grid() {
  for (int i = 0; i < height; i++) {
    for (int j = 0; j < width; j++) {
      grid[i][j] = 0;
    }
  }
}

// Funzione per salvare lo stato iniziale
void save_initial_state() {
  initial_state = allocate_grid(height, width);
  for (int i = 0; i < height; i++) {
    for (int j = 0; j < width; j++) {
      initial_state[i][j] = grid[i][j];
    }
  }
}

// Funzione per ripristinare lo stato iniziale
void restart_game() {
  for (int i = 0; i < height; i++) {
    for (int j = 0; j < width; j++) {
      grid[i][j] = initial_state[i][j];
    }
  }
}

// Funzione per ridimensionare la griglia mantenendo il contenuto centrato
void resize_grid(int new_height, int new_width) {
  // Alloca nuove griglie
  int **new_grid_ptr = allocate_grid(new_height, new_width);
  int **new_next_grid_ptr = allocate_grid(new_height, new_width);

  // Calcola offset per centrare il contenuto vecchio nella nuova griglia
  int offset_y = (new_height - height) / 2;
  int offset_x = (new_width - width) / 2;

  // Copia le celle attive dalla vecchia griglia alla nuova
  for (int i = 0; i < height; i++) {
    for (int j = 0; j < width; j++) {
      int ni = i + offset_y;
      int nj = j + offset_x;

      // Verifica che le nuove coordinate siano all'interno della nuova griglia
      if (ni >= 0 && ni < new_height && nj >= 0 && nj < new_width) {
        new_grid_ptr[ni][nj] = grid[i][j];
      }
    }
  }

  // Libera la memoria delle vecchie griglie
  free_grid(grid);
  free_grid(next_grid);

  // Aggiorna i puntatori globali e le dimensioni
  grid = new_grid_ptr;
  next_grid = new_next_grid_ptr;
  height = new_height;
  width = new_width;

  // Riposiziona il cursore
  cursor_y += offset_y;
  cursor_x += offset_x;

  // Assicura che il cursore rimanga all'interno dei limiti
  if (cursor_y < 0)
    cursor_y = 0;
  if (cursor_y >= height)
    cursor_y = height - 1;
  if (cursor_x < 0)
    cursor_x = 0;
  if (cursor_x >= width)
    cursor_x = width - 1;
}

// Funzione per la modalità edit
void edit_mode() {

  int ch;
  nodelay(stdscr, FALSE);
  draw_grid();

  // Cicla finché non si preme invio, ogni volta viene fatta una draw_grid() per
  // aggiornare la posizione del cursore e le celle
  while (1) {
    ch = getch();
    switch (ch) {
    case KEY_RESIZE:
      // Gestione ridimensionamento dinamico
      resize_grid(LINES - 2, COLS / 2);
      draw_grid();
      break;
    // Movimento del cursore in alto, in basso, a sinistra e a destra
    case KEY_UP:
      cursor_y = (cursor_y - 1 + height) % height;
      draw_grid();
      break;
    case KEY_DOWN:
      cursor_y = (cursor_y + 1) % height;
      draw_grid();
      break;
    case KEY_LEFT:
      cursor_x = (cursor_x - 1 + width) % width;
      draw_grid();
      break;
    case KEY_RIGHT:
      cursor_x = (cursor_x + 1) % width;
      draw_grid();
      break;
    // Attiva/disattiva la cella della stessa posizione del cursore
    case ' ':
      grid[cursor_y][cursor_x] = !grid[cursor_y][cursor_x];
      draw_grid();
      break;
    // Aumenta/Diminuisce la velocità di esecuzione
    case '+':
    case '=':
      current_delay =
          (current_delay > 50000) ? current_delay - 50000 : current_delay;
      draw_grid();
      break;
    case '-':
      current_delay =
          (current_delay < 500000) ? current_delay + 50000 : current_delay;
      draw_grid();
      break;
    // Torna al menu principale
    case 'm':
      is_running = 0;
      show_menu();
      return;
    // Avvia la simulazione
    case '\n':
      // Viene salvato lo stato iniziae della griglia nel caso si voglia
      // ripristinare con "r"
      save_initial_state();
      nodelay(stdscr, TRUE);
      return;
    }
  }
}

// Loop principale del gioco
void game_loop() {

  int ch;
  is_running = 1;
  nodelay(stdscr, TRUE);

  // Quando la simulazione è in esecuzione, il gioco cicla costantemente
  while (is_running) {
    if ((ch = getch()) != ERR) {
      switch (ch) {
      case KEY_RESIZE:
        // Gestione ridimensionamento dinamico durante la simulazione
        resize_grid(LINES - 2, COLS / 2);
        draw_grid();
        break;

      // Aumenta la velocità diminuendo il delay tra un frame e un altro
      case '+':
      case '=':
        current_delay =
            (current_delay > 50000) ? current_delay - 50000 : current_delay;
        draw_grid();
        break;
      // Diminuisce la velocità aumentando il delay tra un frame e un altro
      case '-':
        current_delay =
            (current_delay < 500000) ? current_delay + 50000 : current_delay;
        draw_grid();
        break;
      // Torna al menu principale
      case 'm':
        is_running = 0;
        show_menu();
        return;
      // Esci dal gioco
      case 'q':
        is_running = 0;
        break;
      // Pausa/Play
      case 'p':
        is_paused = !is_paused;
        break;
      // Reset della griglia alle condizioni iniziali
      case 'r':
        restart_game();
        generation = 0;
        // Reset posizione cursore
        cursor_x = width / 2;
        cursor_y = height / 2;
        // Ridisegna la griglia e torna alla modalità edit
        draw_grid();
        edit_mode();
        break;
      // Solo se il gioco è in pausa si può skippare al prossimo frame/step
      case 'n':
        if (is_paused) {
          calculate_next_generation();
          generation++;
          draw_grid();
        }
        break;
      }
    }
    // Se il gioco non è in pausa, calcola la prossima generazione e disegna la
    // griglia
    if (!is_paused) {
      calculate_next_generation();
      generation++;
      draw_grid();
      usleep(current_delay);
    }
  }
  // Disabilita il nodelay per evitare che il terminale si blocchi con l'input
  // da tastiera
  nodelay(stdscr, FALSE);
}

void render_menu(int menu_x, int commands_x, int commands_y) {
  // Clear terminal
  clear();

  // Draw ASCII Title only if there is enough space (approx > 110 cols)
  if (COLS >= 110) {
    // Length of the title and calculation of position to center it
    int text_width = 105;
    int start_x = (COLS - text_width) / 2;
    if (start_x < 0)
      start_x = 0; // Prevent negative position

    // Print title in bold and colored (purple)
    // Print title in bold and colored (purple)
    attron(COLOR_PAIR(2) | A_BOLD);
    mvprintw(LINES / 6 - 4, start_x,
             " ______     ______     __    __     ______        ______     "
             "______        __         __     ______   ______");
    mvprintw(LINES / 6 - 3, start_x,
             " /\\  ___\\   /\\  __ \\   /\\ \"-./  \\   /\\  "
             "___\\      /\\  __ \\   "
             "/\\  ___\\      /\\ \\       /\\ \\   /\\  ___\\ /\\  ___\\  ");
    mvprintw(
        LINES / 6 - 2, start_x,
        "\\ \\ \\__ \\  \\ \\  __ \\  \\ \\ \\-./\\ \\  \\ \\  __\\      \\ "
        "\\ \\/\\ \\  \\ \\  __\\      \\ \\ \\____  \\ \\ \\  \\ \\  __\\ "
        "\\ \\  __\\  ");
    mvprintw(
        LINES / 6 - 1, start_x,
        " \\ \\_____\\  \\ \\_\\ \\_\\  \\ \\_\\ \\ \\_\\  \\ \\_____\\     "
        "\\ \\_____\\  \\ \\_\\         \\ \\_____\\  \\ \\_\\  \\ \\_\\    "
        "\\ \\_____\\");
    mvprintw(LINES / 6, start_x,
             "  \\/_____/   \\/_/\\/_/   \\/_/  \\/_/   \\/_____/      "
             "\\/_____/ "
             "  \\/_/          \\/_____/   \\/_/   \\/_/     \\/_____/");
    attroff(COLOR_PAIR(2) | A_BOLD);
  } else {
    // Fallback title for smaller screens
    const char *simple_title = "GAME OF LIFE";
    attron(COLOR_PAIR(2) | A_BOLD);
    mvprintw(LINES / 6, (COLS - strlen(simple_title)) / 2, "%s", simple_title);
    attroff(COLOR_PAIR(2) | A_BOLD);
  }

  // Draw Commands only if there is enough space (approx > 85 cols)
  // Otherwise hide them to prevent overlap with the menu
  if (COLS > 85) {
    // Ristampa comandi laterali
    mvprintw(commands_y + 1, commands_x,
             "                                                  ");
    attron(COLOR_PAIR(1) | A_BOLD | A_UNDERLINE);
    mvprintw(commands_y + 1, commands_x, "%s",
             strings[current_lang].game_commands);
    attroff(COLOR_PAIR(1) | A_BOLD | A_UNDERLINE);

    mvprintw(commands_y + 2, commands_x,
             "                                                  ");
    mvprintw(commands_y + 2, commands_x, "%s", strings[current_lang].edit_mode);
    mvprintw(commands_y + 3, commands_x,
             "                                                  ");
    mvprintw(commands_y + 3, commands_x, "%s",
             strings[current_lang].move_cursor);
    mvprintw(commands_y + 4, commands_x,
             "                                                  ");
    mvprintw(commands_y + 4, commands_x, "%s",
             strings[current_lang].toggle_cell);
    mvprintw(commands_y + 5, commands_x,
             "                                                  ");
    mvprintw(commands_y + 5, commands_x, "%s",
             strings[current_lang].change_speed);
    mvprintw(commands_y + 6, commands_x,
             "                                                  ");
    mvprintw(commands_y + 6, commands_x, "%s", strings[current_lang].start_sim);

    mvprintw(commands_y + 8, commands_x,
             "                                                  ");
    attron(COLOR_PAIR(1) | A_BOLD | A_UNDERLINE);
    mvprintw(commands_y + 8, commands_x, "%s", strings[current_lang].in_game);
    attroff(COLOR_PAIR(1) | A_BOLD | A_UNDERLINE);

    mvprintw(commands_y + 9, commands_x,
             "                                                  ");
    mvprintw(commands_y + 9, commands_x, "%s",
             strings[current_lang].pause_play);
    mvprintw(commands_y + 10, commands_x,
             "                                                  ");
    mvprintw(commands_y + 10, commands_x, "%s",
             strings[current_lang].next_frame);
    mvprintw(commands_y + 11, commands_x,
             "                                                  ");
    mvprintw(commands_y + 11, commands_x, "%s", strings[current_lang].restart);
    mvprintw(commands_y + 12, commands_x,
             "                                                  ");
    mvprintw(commands_y + 12, commands_x, "%s",
             strings[current_lang].main_menu);
    mvprintw(commands_y + 13, commands_x,
             "                                                  ");
    mvprintw(commands_y + 13, commands_x, "%s", strings[current_lang].quit);
    mvprintw(commands_y + 14, commands_x,
             "                                                  ");
    mvprintw(commands_y + 14, commands_x, "%s",
             strings[current_lang].change_speed);

    mvprintw(commands_y + 16, commands_x,
             "                                                  ");
    attron(COLOR_PAIR(5) | A_BOLD | A_UNDERLINE);
    mvprintw(commands_y + 16, commands_x, "%s",
             strings[current_lang].term_size);
    attroff(COLOR_PAIR(5) | A_BOLD | A_UNDERLINE);
    mvprintw(commands_y + 16,
             commands_x + strlen(strings[current_lang].term_size) + 1,
             " %d x %d          ", COLS / 2, LINES - 2);
  } else {
    // On small screens, just show the terminal size at the bottom or skip it
    // For now, skipping side commands to focus on menu
  }

  // Ristampa opzioni menu
  for (int i = 0; i < num_templates; i++) {
    mvprintw(LINES / 4 + i, menu_x,
             "                                                  "); // Pulisce
    mvprintw(LINES / 4 + i, menu_x, " %s", template_names_tr[i][current_lang]);
  }
  mvprintw(LINES / 4 + num_templates, menu_x,
           "                                                  ");
  mvprintw(LINES / 4 + num_templates, menu_x, " %s",
           strings[current_lang].custom_grid);
  mvprintw(LINES / 4 + num_templates + 1, menu_x,
           "                                                  ");
  mvprintw(LINES / 4 + num_templates + 1, menu_x, " %s",
           strings[current_lang].random_grid);
  mvprintw(LINES / 4 + num_templates + 2, menu_x,
           "                                                  ");
  mvprintw(LINES / 4 + num_templates + 2, menu_x, " %s",
           strings[current_lang].lang_option_label);

  // Update terminal
  refresh();
}

void show_menu() {

  // Calculate central position for the menu
  int menu_x = COLS / 2 - 20;
  int commands_x = 7;
  int commands_y = LINES / 4;

  // Free existing grid memory in case we return to the menu after a simulation
  if (grid != NULL) {
    free_grid(grid);
    free_grid(next_grid);
    if (initial_state != NULL) {
      free_grid(initial_state);
    }
  }

  // Reset global variables
  generation = 0;
  is_paused = 0;
  cursor_x = cursor_y = 0;

  // Render initial menu
  render_menu(menu_x, commands_x, commands_y);

  // Variable for template choice
  int choice = 0;

  // Initial cursor position
  int cursor_pos = 1;
  // The while loop cycles until enter is pressed and handles the cursor spoiler
  // "X" to select the template/custom grid
  while (1) {

    // Clears previous menu elements (cursor only)
    for (int i = 0; i < num_templates + 3; i++) {
      mvprintw(LINES / 4 + i, menu_x - 2, " ");
    }

    // Shows cursor at current position in bold and colored (green)
    attron(COLOR_PAIR(4) | A_BOLD);
    mvprintw(LINES / 4 + (cursor_pos - 1), menu_x - 2, "X");
    attroff(COLOR_PAIR(4) | A_BOLD);
    refresh();

    // Gets keyboard input
    int key = getch();

    if (key == KEY_RESIZE) {
      // Handle terminal resize
      menu_x = COLS / 2 - 20;
      commands_y = LINES / 4;
      render_menu(menu_x, commands_x, commands_y);
      continue; // Skip rest of loop to redraw cursor immediately
    }

    // Handles cursor movement and selection
    // If UP is pressed, the cursor moves up, if DOWN the cursor moves down.
    // The movement also accompanies the increment or decrement of the
    // cursor_pos variable which will be the final choice. The code also takes
    // into account staying within the limits between 1-number_templates
    if (key == KEY_UP) {
      cursor_pos = (cursor_pos > 1) ? cursor_pos - 1 : num_templates + 3;
    } else if (key == KEY_DOWN) {
      cursor_pos = (cursor_pos < num_templates + 3) ? cursor_pos + 1 : 1;
    } else if (key == '\n') {
      if (cursor_pos == num_templates + 3) {
        // Logic for changing language
        current_lang = (current_lang + 1) % 3;
        // Redraw the menu with the new language
        render_menu(menu_x, commands_x, commands_y);
      } else {
        choice = cursor_pos;
        break;
      }
    }
  }

  // Se la scelta è minore o uguale al numero di template disponibili è stato
  // selezionato un template
  if (choice <= num_templates) {

    // Ottieni le dimensioni esatte del terminale facendo spazio in altezza alla
    // barra delle informazioni in gioco Dimezza la larghezza del terminale per
    // avere una perfettamente centrata con la visuale del terminale
    height = LINES - 2;
    width = COLS / 2;

    // Alloca le griglie
    grid = allocate_grid(height, width);
    next_grid = allocate_grid(height, width);

    // Chiama la funzione in templates.h per caricare il template, il quale è un
    // insieme di coordinate. Ogni coordinata è un punto della griglia che verrà
    // attivato tutto il resto sarà di default disattivato
    load_template_centered(templates[choice - 1], grid, height, width);

  } else if (choice == num_templates + 1) { // Custom Grid
    // Altrimenti se è stata scelta la griglia personalzzata
    // Pulisce il terminale e abilita l'echo per la lettura delle dimensioni
    clear();
    echo();
    char input[32];
    mvprintw(LINES / 4, COLS / 2 - 20, strings[current_lang].width_prompt,
             MIN_SIZE, COLS / 2);
    refresh();
    // Legge la larghezza della griglia
    getstr(input);
    width = atoi(input);

    mvprintw(LINES / 4 + 2, COLS / 2 - 20, strings[current_lang].height_prompt,
             MIN_SIZE, LINES - 2);
    refresh();
    // Legge l'altezza della griglia
    getstr(input);
    height = atoi(input);

    // Disabilita l'echo degli input
    noecho();

    // Se le dimensioni non sono valide termina il gioco
    // Le dimensioni devono essere comprese tra MIN_SIZE (10) e i limiti del
    // terminale
    if (width < MIN_SIZE || width > COLS / 2 || height < MIN_SIZE ||
        height > LINES - 2) {
      endwin();
      printf("%s\n", strings[current_lang].invalid_size);
      exit(1);
    }

    // Alloca le griglie
    grid = allocate_grid(height, width);
    next_grid = allocate_grid(height, width);
  } else { // Random Grid (choice == num_templates + 2)
    // Usa dimensioni massime per la griglia casuale
    height = LINES - 2;
    width = COLS / 2;

    grid = allocate_grid(height, width);
    next_grid = allocate_grid(height, width);

    // Popola casualmente
    for (int i = 0; i < height; i++) {
      for (int j = 0; j < width; j++) {
        grid[i][j] =
            (rand() % 5 == 0) ? 1 : 0; // 20% possibilità di essere viva
      }
    }
  }

  // In entrambi i casi si passa alla modalità edit e successivamente al game
  // loop
  edit_mode();
  game_loop();
}

int main(int argc, char *argv[]) {
  // Inizializzazione ncurses
  initscr();
  // Disabilita il buffering della riga di input
  cbreak();
  // Disabilita l'echo dei caratteri digitati
  noecho();
  // Abilita l'uso dei tasti funzione come le frecce
  keypad(stdscr, TRUE);
  // Nasconde il cursore
  curs_set(0);

  // Inizializzazione colori personalizzati per il terminale
  start_color();

  // Definizione colori personalizzati
  init_color(7, 51, 98, 153);    // #0d1927 - Blu scuro (sfondo)
  init_color(8, 494, 243, 624);  // #7e3e9f - Viola
  init_color(9, 773, 255, 204);  // #c54134 - Rosso
  init_color(10, 80, 400, 380);  // #1d857a - Verde
  init_color(11, 36, 478, 820);  // #247ad1 - Blu chiaro
  init_color(12, 784, 800, 804); // #c8cccd - Grigio chiaro

  // Coppie di colori
  init_pair(1, 9, 7);  // Rosso su blu scuro
  init_pair(2, 8, 7);  // Viola su blu scuro
  init_pair(3, 12, 7); // Grigio chiaro su blu scuro
  init_pair(4, 10, 7); // Verde su blu scuro
  init_pair(5, 11, 7); // Blu chiaro su blu scuro

  // Imposta il colore dello sfondo
  bkgd(COLOR_PAIR(3));

  // Seed per la generazione casuale
  srand(time(NULL));

  setlocale(LC_ALL, "");

  // Controllo argomenti CLI
  int start_random = 0;
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--random") == 0) {
      start_random = 1;
      break;
    }
  }

  if (start_random) {
    // Reset global variables
    generation = 0;
    is_paused = 0;
    cursor_x = cursor_y = 0;

    // Set dimensions
    height = LINES - 2;
    width = COLS / 2;

    // Allocate and populate grid
    grid = allocate_grid(height, width);
    next_grid = allocate_grid(height, width);

    for (int i = 0; i < height; i++) {
      for (int j = 0; j < width; j++) {
        grid[i][j] = (rand() % 5 == 0) ? 1 : 0;
      }
    }

    save_initial_state();
    game_loop();
  } else {
    // Avvio menu del gioco
    show_menu();
  }

  // Termina il gioco
  endwin();
  return 0;
}