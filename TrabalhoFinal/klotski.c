#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

#define MAX_R 10
#define MAX_C 10
#define MAX_BOARD_SIZE (MAX_R * MAX_C)

/* limite de estados na BFS (5 milhões) */
#define MAX_NODES 5000000

/* tabela de hash de visitados (primo grande ~3 milhões) */
#define VISITED_TABLE_SIZE 3000001

/* limite razoável para grupos do arquivo */
#define MAX_GROUPS 32
#define MAX_GROUP_LETTERS 64

/* ------------------ Estruturas básicas ------------------ */

typedef struct {
    int rows;
    int cols;
    char cells[MAX_R][MAX_C];
} Board;

typedef struct {
    int rows;
    int cols;
    char cells[MAX_R][MAX_C];
} GoalPattern;

/*
 * Node otimizado:
 * - Board (tabuleiro)
 * - parent_index: índice do nó pai
 * - last_move_piece: qual peça se moveu para chegar neste nó
 * - last_dr, last_dc: direção desse movimento
 */
typedef struct {
    Board board;
    int parent_index;
    unsigned char last_move_piece;
    signed char last_dr;
    signed char last_dc;
} Node;

/* Para geração de movimentos: células de uma peça */
typedef struct {
    int count;
    int r[MAX_BOARD_SIZE];
    int c[MAX_BOARD_SIZE];
} PieceCells;

/* Entrada da tabela hash de estados visitados */
typedef struct {
    int used;
    char key[MAX_BOARD_SIZE + 1];  /* string serializada do tabuleiro canônico */
} VisitedEntry;

/* Grupos de peças (letras com mesmo formato) */
typedef struct {
    int count;
    unsigned char letters[MAX_GROUP_LETTERS]; /* letras que pertencem a este grupo */
} PieceGroup;

/* ------------------ Globais ------------------ */

static Node g_nodes[MAX_NODES];
static int g_front = 0;
static int g_back = 0;
static VisitedEntry g_visited[VISITED_TABLE_SIZE];

/* grupos lidos do arquivo */
static int g_num_groups = 0;
static PieceGroup g_groups[MAX_GROUPS];
static int g_group_of[256]; /* para cada char, qual grupo ele pertence, ou -1 */

static int g_printed_limit = 0;

/* ------------------ Utilidades ------------------ */

/* Remove \n e \r do final da linha */
static void chomp(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len-1] == '\n' || s[len-1] == '\r')) {
        s[len-1] = '\0';
        len--;
    }
}

/* Verifica se a linha pode ser uma linha de matriz (somente letras, '.', '0') */
static int is_board_line(const char *s, int expected_cols, int allow_zero) {
    int len = (int)strlen(s);
    if (len == 0) return 0;
    if (expected_cols > 0 && len != expected_cols) return 0;

    for (int i = 0; i < len; i++) {
        char c = s[i];
        if (c == '.' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
            continue;
        }
        if (c == '0' && allow_zero) {
            continue;
        }
        return 0;
    }
    if (!allow_zero) {
        for (int i = 0; i < len; i++) {
            if (s[i] == '0') return 0;
        }
    }
    return 1;
}

/* Hash FNV-1a 64 bits para string de tabuleiro */
static uint64_t hash_string(const char *s) {
    uint64_t h = 1469598103934665603ULL;
    while (*s) {
        h ^= (unsigned char)(*s);
        h *= 1099511628211ULL;
        s++;
    }
    return h;
}

/* ------------------ Canonização usando grupos ------------------ */

/*
   Para reduzir estados equivalentes (permutação de letras dentro de um grupo),
   geramos uma string "canônica" do tabuleiro:

   - Para cada grupo:
       * descobre quais letras daquele grupo aparecem no tabuleiro
       * para cada letra, pega a primeira posição (linha,coluna) em que ela aparece
       * ordena essas letras por (linha,coluna)
       * mapeia a 1ª da ordem para a 1ª letra do grupo, a 2ª para a 2ª, etc.
   - Aplica esse mapeamento ao tabuleiro só na hora de gerar a chave da hash.
*/
static void board_to_canonical_string(const Board *b, char *out) {
    unsigned char effective[256];
    for (int i = 0; i < 256; i++) {
        effective[i] = (unsigned char)i;
    }

    for (int g = 0; g < g_num_groups; g++) {
        PieceGroup *grp = &g_groups[g];
        if (grp->count <= 1) continue;

        int letter_index[256];
        for (int i = 0; i < 256; i++) {
            letter_index[i] = -1;
        }

        unsigned char present_letters[MAX_GROUP_LETTERS];
        int top_row[MAX_GROUP_LETTERS];
        int top_col[MAX_GROUP_LETTERS];
        int present_count = 0;

        for (int r = 0; r < b->rows; r++) {
            for (int c = 0; c < b->cols; c++) {
                unsigned char ch = (unsigned char)b->cells[r][c];
                if (g_group_of[ch] != g) continue;

                if (letter_index[ch] == -1) {
                    int idx = present_count;
                    letter_index[ch] = idx;
                    present_letters[idx] = ch;
                    top_row[idx] = r;
                    top_col[idx] = c;
                    present_count++;
                }
            }
        }

        if (present_count <= 1) continue;

        int order[MAX_GROUP_LETTERS];
        for (int i = 0; i < present_count; i++) {
            order[i] = i;
        }

        for (int i = 1; i < present_count; i++) {
            int j = i;
            while (j > 0) {
                int a = order[j-1];
                int bidx = order[j];
                if (top_row[a] < top_row[bidx] ||
                    (top_row[a] == top_row[bidx] && top_col[a] <= top_col[bidx])) {
                    break;
                }
                int tmp = order[j-1];
                order[j-1] = order[j];
                order[j] = tmp;
                j--;
            }
        }

        for (int rank = 0; rank < present_count && rank < grp->count; rank++) {
            int idx = order[rank];
            unsigned char orig = present_letters[idx];
            unsigned char canon = grp->letters[rank];
            effective[orig] = canon;
        }
    }

    int k = 0;
    for (int r = 0; r < b->rows; r++) {
        for (int c = 0; c < b->cols; c++) {
            unsigned char ch = (unsigned char)b->cells[r][c];
            out[k++] = (char)effective[ch];
        }
    }
    out[k] = '\0';
}

/* Verifica se o tabuleiro já foi visitado; se não, insere na tabela.
   Usa a string CANÔNICA baseada em grupos.
   Retorna 1 se já estava, 0 se foi inserido agora. */
static int visited_contains_or_add(const Board *b) {
    char key[MAX_BOARD_SIZE + 1];
    board_to_canonical_string(b, key);
    uint64_t h = hash_string(key);
    unsigned long idx = (unsigned long)(h % VISITED_TABLE_SIZE);

    while (g_visited[idx].used) {
        if (strcmp(g_visited[idx].key, key) == 0) {
            return 1; /* já visitado (estado equivalente) */
        }
        idx = (idx + 1) % VISITED_TABLE_SIZE;
    }

    g_visited[idx].used = 1;
    strcpy(g_visited[idx].key, key);
    return 0;
}

/* Imprime um tabuleiro */
static void print_board(const Board *b) {
    for (int r = 0; r < b->rows; r++) {
        for (int c = 0; c < b->cols; c++) {
            putchar(b->cells[r][c]);
        }
        putchar('\n');
    }
}

/* ------------------ Parsing do arquivo ------------------ */

static void parse_groups(FILE *f, const char *first_line) {
    char line[256];

    g_num_groups = 0;
    for (int i = 0; i < 256; i++) g_group_of[i] = -1;

    int num_groups = 0;

    if (first_line && first_line[0] != '\0') {
        num_groups = atoi(first_line);
    }

    while (num_groups == 0 && fgets(line, sizeof(line), f)) {
        chomp(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        num_groups = atoi(line);
        break;
    }

    if (num_groups <= 0) {
        return;
    }

    int groups_read = 0;
    while (groups_read < num_groups && fgets(line, sizeof(line), f)) {
        chomp(line);
        if (line[0] == '\0' || line[0] == '#') continue;

        if (g_num_groups >= MAX_GROUPS) break;

        PieceGroup *grp = &g_groups[g_num_groups];
        grp->count = 0;

        char *tok = strtok(line, " \t");
        while (tok && grp->count < MAX_GROUP_LETTERS) {
            if (isalpha((unsigned char)tok[0])) {
                unsigned char ch = (unsigned char)tok[0];
                grp->letters[grp->count++] = ch;
            }
            tok = strtok(NULL, " \t");
        }

        for (int i = 0; i < grp->count; i++) {
            g_group_of[ grp->letters[i] ] = g_num_groups;
        }

        g_num_groups++;
        groups_read++;
    }
}

static int parse_file(const char *filename, Board *start, GoalPattern *goal) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        perror("Erro ao abrir arquivo");
        return 0;
    }

    char line[256];
    int reading_initial = 1;
    int reading_goal = 0;
    int initial_rows = 0;
    int goal_rows = 0;
    int cols = -1;

    int have_pending_line_for_groups = 0;
    char pending_line[256] = {0};

    for (int r = 0; r < MAX_R; r++) {
        for (int c = 0; c < MAX_C; c++) {
            start->cells[r][c] = '.';
            goal->cells[r][c] = '0';
        }
    }

    g_num_groups = 0;
    for (int i = 0; i < 256; i++) g_group_of[i] = -1;

    while (fgets(line, sizeof(line), f)) {
        chomp(line);

        if (line[0] == '\0') continue;
        if (line[0] == '#') continue;

        if (reading_initial) {
            if (cols < 0) {
                if (!is_board_line(line, -1, 0)) {
                    fprintf(stderr, "Linha inválida para matriz inicial: %s\n", line);
                    fclose(f);
                    return 0;
                }
                cols = (int)strlen(line);
            }

            int has_zero = 0;
            for (int i = 0; line[i]; i++) {
                if (line[i] == '0') {
                    has_zero = 1;
                    break;
                }
            }

            if (!has_zero) {
                if (!is_board_line(line, cols, 0)) {
                    fprintf(stderr, "Linha inválida na matriz inicial: %s\n", line);
                    fclose(f);
                    return 0;
                }
                if (initial_rows >= MAX_R) {
                    fprintf(stderr, "Muitas linhas na matriz inicial.\n");
                    fclose(f);
                    return 0;
                }
                for (int c = 0; c < cols; c++) {
                    start->cells[initial_rows][c] = line[c];
                }
                initial_rows++;
            } else {
                reading_initial = 0;
                reading_goal = 1;

                if (!is_board_line(line, cols, 1)) {
                    fprintf(stderr, "Linha inválida na matriz solução: %s\n", line);
                    fclose(f);
                    return 0;
                }
                if (goal_rows >= MAX_R) {
                    fprintf(stderr, "Muitas linhas na matriz solução.\n");
                    fclose(f);
                    return 0;
                }
                for (int c = 0; c < cols; c++) {
                    goal->cells[goal_rows][c] = line[c];
                }
                goal_rows++;
            }
        }
        else if (reading_goal) {
            if (is_board_line(line, cols, 1)) {
                if (goal_rows >= MAX_R) {
                    fprintf(stderr, "Muitas linhas na matriz solução.\n");
                    fclose(f);
                    return 0;
                }
                for (int c = 0; c < cols; c++) {
                    goal->cells[goal_rows][c] = line[c];
                }
                goal_rows++;
            } else {
                have_pending_line_for_groups = 1;
                strncpy(pending_line, line, sizeof(pending_line) - 1);
                pending_line[sizeof(pending_line)-1] = '\0';
                reading_goal = 0;
                break;
            }
        }
    }

    if (goal_rows == 0) {
        fprintf(stderr, "Matriz solução não encontrada no arquivo.\n");
        fclose(f);
        return 0;
    }

    start->rows = initial_rows;
    start->cols = cols;
    goal->rows = goal_rows;
    goal->cols = cols;

    if (goal->rows != start->rows || goal->cols != start->cols) {
        fprintf(stderr, "Dimensões da matriz inicial e solução não coincidem.\n");
        fclose(f);
        return 0;
    }

    if (have_pending_line_for_groups) {
        parse_groups(f, pending_line);
    } else {
        parse_groups(f, NULL);
    }

    fclose(f);
    return 1;
}

/* ------------------ Verificação de objetivo ------------------ */

static int is_goal(const Board *b, const GoalPattern *g) {
    for (int r = 0; r < g->rows; r++) {
        for (int c = 0; c < g->cols; c++) {
            char target = g->cells[r][c];
            if (target == '0') continue;
            if (b->cells[r][c] != target) return 0;
        }
    }
    return 1;
}

/* ------------------ Geração de movimentos ------------------ */

static int collect_pieces(const Board *b, PieceCells pieces[256], unsigned char piece_list[256]) {
    int num_pieces = 0;
    int used[256] = {0};

    for (int r = 0; r < b->rows; r++) {
        for (int c = 0; c < b->cols; c++) {
            char ch = b->cells[r][c];
            if (ch == '.') continue;
            unsigned char u = (unsigned char)ch;
            if (!used[u]) {
                used[u] = 1;
                piece_list[num_pieces++] = u;
                pieces[u].count = 0;
            }
            PieceCells *pc = &pieces[u];
            pc->r[pc->count] = r;
            pc->c[pc->count] = c;
            pc->count++;
        }
    }
    return num_pieces;
}

static int try_move_piece(const Board *b, unsigned char piece_char, const PieceCells *pc,
                          int dr, int dc, Board *out_board) {
    for (int i = 0; i < pc->count; i++) {
        int nr = pc->r[i] + dr;
        int nc = pc->c[i] + dc;
        if (nr < 0 || nr >= b->rows || nc < 0 || nc >= b->cols) {
            return 0;
        }
        char dest = b->cells[nr][nc];
        if (dest != '.' && dest != (char)piece_char) {
            return 0;
        }
    }

    *out_board = *b;

    for (int i = 0; i < pc->count; i++) {
        int r = pc->r[i];
        int c = pc->c[i];
        out_board->cells[r][c] = '.';
    }

    for (int i = 0; i < pc->count; i++) {
        int nr = pc->r[i] + dr;
        int nc = pc->c[i] + dc;
        out_board->cells[nr][nc] = (char)piece_char;
    }

    return 1;
}

static void describe_move(char *buf, size_t buf_size,
                          unsigned char piece_char, int dr, int dc) {
    const char *dir = "";
    if (dr == -1 && dc == 0) dir = "cima";
    else if (dr == 1 && dc == 0) dir = "baixo";
    else if (dr == 0 && dc == -1) dir = "esquerda";
    else if (dr == 0 && dc == 1) dir = "direita";
    else dir = "desconhecida";

    snprintf(buf, buf_size, "Peça %c para %s", piece_char, dir);
}

static void generate_successors(int current_index) {
    static const int dr[4] = {-1, 1, 0, 0};
    static const int dc[4] = {0, 0, -1, 1};

    Board *b = &g_nodes[current_index].board;
    PieceCells pieces[256];
    unsigned char piece_list[256];
    int num_pieces = collect_pieces(b, pieces, piece_list);

    for (int p = 0; p < num_pieces; p++) {
        unsigned char pc_char = piece_list[p];
        PieceCells *pcell = &pieces[pc_char];

        for (int d = 0; d < 4; d++) {
            Board new_board;
            if (try_move_piece(b, pc_char, pcell, dr[d], dc[d], &new_board)) {
                if (!visited_contains_or_add(&new_board)) {
                    if (g_back >= MAX_NODES) {
                        if (!g_printed_limit) {
                            fprintf(stderr,
                                    "Limite de estados (%d) atingido. "
                                    "Continuando apenas com os estados já enfileirados.\n",
                                    MAX_NODES);
                            g_printed_limit = 1;
                        }
                        return;
                    }
                    g_nodes[g_back].board = new_board;
                    g_nodes[g_back].parent_index = current_index;
                    g_nodes[g_back].last_move_piece = pc_char;
                    g_nodes[g_back].last_dr = (signed char)dr[d];
                    g_nodes[g_back].last_dc = (signed char)dc[d];
                    g_back++;
                }
            }
        }
    }
}

/* ------------------ BFS e reconstrução de caminho ------------------ */

static void print_solution_path(int goal_index) {
    static char move_buf[64];
    int *indices = malloc(sizeof(int) * MAX_NODES);
    if (!indices) {
        fprintf(stderr, "Falha ao alocar memória para reconstrução do caminho.\n");
        return;
    }

    int length = 0;
    int idx = goal_index;

    while (idx != -1 && length < MAX_NODES) {
        indices[length++] = idx;
        idx = g_nodes[idx].parent_index;
    }

    printf("Solução encontrada em %d movimentos.\n\n", length - 1);

    for (int i = length - 1; i >= 0; i--) {
        int node_idx = indices[i];
        printf("=== Passo %d ===\n", length - 1 - i);
        print_board(&g_nodes[node_idx].board);
        if (i != length - 1) {
            Node *n = &g_nodes[node_idx];
            describe_move(move_buf, sizeof(move_buf),
                          n->last_move_piece, n->last_dr, n->last_dc);
            printf("Movimento: %s\n", move_buf);
        }
        printf("\n");
    }

    free(indices);
}

static int bfs_solve(const Board *start, const GoalPattern *goal) {
    g_front = g_back = 0;
    memset(g_visited, 0, sizeof(g_visited));
    g_printed_limit = 0;

    g_nodes[g_back].board = *start;
    g_nodes[g_back].parent_index = -1;
    g_nodes[g_back].last_move_piece = 0;
    g_nodes[g_back].last_dr = 0;
    g_nodes[g_back].last_dc = 0;
    visited_contains_or_add(start);
    g_back++;

    while (g_front < g_back) {
        int current_index = g_front++;
        Board *b = &g_nodes[current_index].board;

        if (is_goal(b, goal)) {
            print_solution_path(current_index);
            return 1;
        }

        generate_successors(current_index);
    }

    printf("Nenhuma solução encontrada dentro do limite de %d estados.\n",
           MAX_NODES);
    return 0;
}

/* ------------------ main ------------------ */

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s <arquivo do puzzle.txt>\n", argv[0]);
        return EXIT_FAILURE;
    }

    Board start;
    GoalPattern goal;

    if (!parse_file(argv[1], &start, &goal)) {
        fprintf(stderr, "Falha ao ler o puzzle.\n");
        return EXIT_FAILURE;
    }

    printf("Puzzle lido com sucesso. Dimensoes: %dx%d\n\n", start.rows, start.cols);
    printf("Tabuleiro inicial:\n");
    print_board(&start);
    printf("\nPadrao de solucao (0 = indiferente):\n");
    for (int r = 0; r < goal.rows; r++) {
        for (int c = 0; c < goal.cols; c++) {
            putchar(goal.cells[r][c]);
        }
        putchar('\n');
    }
    printf("\nIniciando busca...\n\n");

    bfs_solve(&start, &goal);

    return EXIT_SUCCESS;
}
