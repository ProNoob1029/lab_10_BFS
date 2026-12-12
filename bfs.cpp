/*
 *  Author: Morar Dragoș Bogdan
 *  Group: 30424
 *  Lab: 10
 *  Subject: BFS (Breadth-First Search)
 *      Implementation:
 *  get_neighbors: checks up, down, left, right -> O(1), skips out-of-bounds
 *  and wall cells (mat[r][c] != 0).
 *  bfs: standard Cormen BFS with a simple array queue -> O(V + E) time,
 *  O(V) extra memory for the queue. Marks reachable nodes COLOR_BLACK with
 *  shortest dist and parent pointers.
 *  print_bfs_tree: adapts T1 from multiway trees (R1 parent array -> R2
 *  children arrays in 2 passes, then recursive pretty print) -> O(n) time
 *  and O(n) extra memory.
 *      Performance:
 *  Random connected graphs are built by first making a random spanning tree
 *  (V - 1 edges) and then picking the remaining E - (V - 1) edges randomly
 *  without duplicates.
 *  Chart 1 (bfs-edges, V = 100 fixed, E = 1000..4500): linear growth with E
 *  (2 ops per undirected edge, since each edge is checked from both ends).
 *  Chart 2 (bfs-vertices, E = 4500 fixed, V = 100..200): linear growth with V
 *  (9 ops per vertex from init + queue/color updates), offset by the constant
 *  2*E = 9000 from the 4500 fixed edges.
 *  Both charts confirm the theoretical O(V + E) complexity.
 *      Bonus:
 *  shortest_path: runs bfs from start and walks parent pointers back from end
 *  into path[] in order -> O(V + E) time, returns -1 if unreachable.
 *  Knight reachability (run knight / knight_demo command): on an empty
 *  8x8 board starting from (0, 0), BFS reaches all 64 squares (max dist 6).
 *  Empty boards with unreachable squares from (0, 0): 3x3 (center (1, 1) has
 *  no valid moves -> 8/9 reached), 2x2 (1/4), 2x4 (2/8), 3x2 (2/6).
 */

#include <stdlib.h>
#include <string.h>
#include <iostream>
#include "bfs.h"

int get_neighbors(const Grid *grid, Point p, Point neighb[])
{
    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    int count = 0;

    for(int i = 0; i < 4; ++i){
        int r = p.row + dr[i];
        int c = p.col + dc[i];
        if(r >= 0 && r < grid->rows && c >= 0 && c < grid->cols && grid->mat[r][c] == 0){
            neighb[count].row = r;
            neighb[count].col = c;
            count++;
        }
    }
    return count;
}

int get_knight_neighbors(const Grid *grid, Point p, Point neighb[])
{
    int dr[8] = {-2, -2, -1, -1, 1, 1, 2, 2};
    int dc[8] = {-1, 1, -2, 2, -2, 2, -1, 1};
    int count = 0;

    for(int i = 0; i < 8; ++i){
        int r = p.row + dr[i];
        int c = p.col + dc[i];
        if(r >= 0 && r < grid->rows && c >= 0 && c < grid->cols && grid->mat[r][c] == 0){
            neighb[count].row = r;
            neighb[count].col = c;
            count++;
        }
    }
    return count;
}

void build_graph_from_grid(const Grid *grid, Graph *graph, int knightMode)
{
    //we need to keep the nodes in a matrix, so we can easily refer to a position in the grid
    Node *nodes[MAX_ROWS][MAX_COLS];
    int i, j, k;
    Point neighb[8];

    //compute how many nodes we have and allocate each node
    graph->nrNodes = 0;
    for(i=0; i<grid->rows; ++i){
        for(j=0; j<grid->cols; ++j){
            if(grid->mat[i][j] == 0){
                nodes[i][j] = (Node*)malloc(sizeof(Node));
                memset(nodes[i][j], 0, sizeof(Node)); //initialize all fields with 0/NULL
                nodes[i][j]->position.row = i;
                nodes[i][j]->position.col = j;
                ++graph->nrNodes;
            }else{
                nodes[i][j] = NULL;
            }
        }
    }
    graph->v = (Node**)malloc(graph->nrNodes * sizeof(Node*));
    k = 0;
    for(i=0; i<grid->rows; ++i){
        for(j=0; j<grid->cols; ++j){
            if(nodes[i][j] != NULL){
                graph->v[k++] = nodes[i][j];
            }
        }
    }

    //compute the adjacency list for each node
    for(i=0; i<graph->nrNodes; ++i){
        if(knightMode){
            graph->v[i]->adjSize = get_knight_neighbors(grid, graph->v[i]->position, neighb);
        }else{
            graph->v[i]->adjSize = get_neighbors(grid, graph->v[i]->position, neighb);
        }
        if(graph->v[i]->adjSize != 0){
            graph->v[i]->adj = (Node**)malloc(graph->v[i]->adjSize * sizeof(Node*));
            k = 0;
            for(j=0; j<graph->v[i]->adjSize; ++j){
                if( neighb[j].row >= 0 && neighb[j].row < grid->rows &&
                    neighb[j].col >= 0 && neighb[j].col < grid->cols &&
                    grid->mat[neighb[j].row][neighb[j].col] == 0){
                        graph->v[i]->adj[k++] = nodes[neighb[j].row][neighb[j].col];
                }
            }
            if(k < graph->v[i]->adjSize){
                //get_neighbors returned some invalid neighbors
                graph->v[i]->adjSize = k;
                graph->v[i]->adj = (Node**)realloc(graph->v[i]->adj, k * sizeof(Node*));
            }
        }
    }
}

void grid_to_graph(const Grid *grid, Graph *graph)
{
    build_graph_from_grid(grid, graph, 0);
}

void free_graph(Graph *graph)
{
    if(graph->v != NULL){
        for(int i=0; i<graph->nrNodes; ++i){
            if(graph->v[i] != NULL){
                if(graph->v[i]->adj != NULL){
                    free(graph->v[i]->adj);
                    graph->v[i]->adj = NULL;
                }
                graph->v[i]->adjSize = 0;
                free(graph->v[i]);
                graph->v[i] = NULL;
            }
        }
        free(graph->v);
        graph->v = NULL;
    }
    graph->nrNodes = 0;
}

void bfs(Graph *graph, Node *s, Operation *op)
{
    if(graph == NULL || s == NULL || graph->nrNodes <= 0){
        return;
    }

    for(int i = 0; i < graph->nrNodes; ++i){
        graph->v[i]->color = COLOR_WHITE;
        graph->v[i]->dist = 0;
        graph->v[i]->parent = NULL;
        if(op != NULL) op->count(3);
    }

    Node **queue = (Node**)malloc(graph->nrNodes * sizeof(Node*));
    int head = 0;
    int tail = 0;

    s->color = COLOR_GRAY;
    s->dist = 0;
    s->parent = NULL;
    queue[tail++] = s;
    if(op != NULL) op->count(4);

    while(head < tail){
        Node *u = queue[head++];
        if(op != NULL) op->count();

        for(int i = 0; i < u->adjSize; ++i){
            Node *v = u->adj[i];
            if(op != NULL) op->count();
            if(v->color == COLOR_WHITE){
                v->color = COLOR_GRAY;
                v->dist = u->dist + 1;
                v->parent = u;
                queue[tail++] = v;
                if(op != NULL) op->count(4);
            }
        }

        u->color = COLOR_BLACK;
        if(op != NULL) op->count();
    }

    free(queue);
}

void print_tree_rec(int node, int **children, int *childCount, Point *repr, int level)
{
    for(int i = 0; i < level; ++i){
        std::cout << "    ";
    }
    std::cout << "(" << repr[node].row << ", " << repr[node].col << ")\n";

    for(int i = 0; i < childCount[node]; ++i){
        print_tree_rec(children[node][i], children, childCount, repr, level + 1);
    }
}

void print_bfs_tree(Graph *graph)
{
    //first, we will represent the BFS tree as a parent array
    int n = 0; //the number of nodes
    int *p = NULL; //the parent array
    Point *repr = NULL; //the representation for each element in p

    //some of the nodes in graph->v may not have been reached by BFS
    //p and repr will contain only the reachable nodes
    int *transf = (int*)malloc(graph->nrNodes * sizeof(int));
    for(int i=0; i<graph->nrNodes; ++i){
        if(graph->v[i]->color == COLOR_BLACK){
            transf[i] = n;
            ++n;
        }else{
            transf[i] = -1;
        }
    }
    if(n == 0){
        //no BFS tree
        free(transf);
        return;
    }

    int err = 0;
    p = (int*)malloc(n * sizeof(int));
    repr = (Point*)malloc(n * sizeof(Node));
    for(int i=0; i<graph->nrNodes && !err; ++i){
        if(graph->v[i]->color == COLOR_BLACK){
            if(transf[i] < 0 || transf[i] >= n){
                err = 1;
            }else{
                repr[transf[i]] = graph->v[i]->position;
                if(graph->v[i]->parent == NULL){
                    p[transf[i]] = -1;
                }else{
                    err = 1;
                    for(int j=0; j<graph->nrNodes; ++j){
                        if(graph->v[i]->parent == graph->v[j]){
                            if(transf[j] >= 0 && transf[j] < n){
                                p[transf[i]] = transf[j];
                                err = 0;
                            }
                            break;
                        }
                    }
                }
            }
        }
    }
    free(transf);
    transf = NULL;

    if(!err){
        // T1 (R1 -> R2): count children per parent, allocate exact child arrays, then fill
        int *childCount = (int*)calloc(n, sizeof(int));
        int root = -1;
        for(int i = 0; i < n; ++i){
            if(p[i] == -1){
                root = i;
            }else{
                childCount[p[i]]++;
            }
        }

        int **children = (int**)calloc(n, sizeof(int*));
        for(int i = 0; i < n; ++i){
            if(childCount[i] > 0){
                children[i] = (int*)malloc(childCount[i] * sizeof(int));
            }
        }

        int *filled = (int*)calloc(n, sizeof(int));
        for(int i = 0; i < n; ++i){
            if(p[i] != -1){
                int par = p[i];
                children[par][filled[par]++] = i;
            }
        }

        if(root != -1){
            print_tree_rec(root, children, childCount, repr, 0);
        }

        for(int i = 0; i < n; ++i){
            if(children[i] != NULL){
                free(children[i]);
            }
        }
        free(children);
        free(childCount);
        free(filled);
    }

    if(p != NULL){
        free(p);
        p = NULL;
    }
    if(repr != NULL){
        free(repr);
        repr = NULL;
    }
}

int shortest_path(Graph *graph, Node *start, Node *end, Node *path[])
{
    if(graph == NULL || start == NULL || end == NULL){
        return -1;
    }

    bfs(graph, start);

    if(end->color != COLOR_BLACK){
        return -1;
    }

    int len = end->dist + 1;
    if(len > 1000){
        return -1;
    }

    Node *curr = end;
    for(int i = len - 1; i >= 0; --i){
        path[i] = curr;
        curr = curr->parent;
    }

    return len;
}

void generate_random_connected_graph(Graph *graph, int nrEdges)
{
    int V = graph->nrNodes;
    int *adjMat = (int*)calloc(V * V, sizeof(int));
    int *deg = (int*)calloc(V, sizeof(int));

    // random vertex permutation for a random spanning tree (guarantees connectivity)
    int *perm = (int*)malloc(V * sizeof(int));
    for(int i = 0; i < V; ++i){
        perm[i] = i;
    }
    for(int i = V - 1; i > 0; --i){
        int j = rand() % (i + 1);
        int tmp = perm[i];
        perm[i] = perm[j];
        perm[j] = tmp;
    }

    for(int i = 1; i < V; ++i){
        int u = perm[i];
        int v = perm[rand() % i];
        adjMat[u * V + v] = 1;
        adjMat[v * V + u] = 1;
        deg[u]++;
        deg[v]++;
    }

    // collect remaining candidate edges and pick the needed ones randomly
    int maxPairs = V * (V - 1) / 2;
    int *eu = (int*)malloc(maxPairs * sizeof(int));
    int *ev = (int*)malloc(maxPairs * sizeof(int));
    int candCount = 0;

    for(int u = 0; u < V; ++u){
        for(int v = u + 1; v < V; ++v){
            if(adjMat[u * V + v] == 0){
                eu[candCount] = u;
                ev[candCount] = v;
                candCount++;
            }
        }
    }

    int needed = nrEdges - (V - 1);
    for(int i = 0; i < needed && i < candCount; ++i){
        int k = i + rand() % (candCount - i);
        int u = eu[k];
        int v = ev[k];
        eu[k] = eu[i];
        ev[k] = ev[i];

        adjMat[u * V + v] = 1;
        adjMat[v * V + u] = 1;
        deg[u]++;
        deg[v]++;
    }

    // build adjacency lists
    for(int i = 0; i < V; ++i){
        graph->v[i]->adjSize = deg[i];
        if(deg[i] > 0){
            graph->v[i]->adj = (Node**)malloc(deg[i] * sizeof(Node*));
            int idx = 0;
            for(int j = 0; j < V; ++j){
                if(adjMat[i * V + j]){
                    graph->v[i]->adj[idx++] = graph->v[j];
                }
            }
        }
    }

    free(eu);
    free(ev);
    free(perm);
    free(deg);
    free(adjMat);
}

void check_knight_board(int rows, int cols)
{
    Grid board;
    memset(&board, 0, sizeof(Grid));
    board.rows = rows;
    board.cols = cols;

    Graph graph;
    memset(&graph, 0, sizeof(Graph));
    build_graph_from_grid(&board, &graph, 1);

    bfs(&graph, graph.v[0]);

    int reached = 0;
    int maxDist = 0;
    std::cout << "Knight BFS on " << rows << "x" << cols << " empty board from (0, 0):\n";
    for(int r = 0; r < rows; ++r){
        for(int c = 0; c < cols; ++c){
            Node *node = graph.v[r * cols + c];
            if(node->color == COLOR_BLACK){
                reached++;
                if(node->dist > maxDist){
                    maxDist = node->dist;
                }
                std::cout << " " << node->dist;
            }else{
                std::cout << " X";
            }
        }
        std::cout << "\n";
    }
    std::cout << "Reached " << reached << " / " << (rows * cols)
              << " squares (max dist = " << maxDist << ")\n\n";

    free_graph(&graph);
}

void knight_demo()
{
    check_knight_board(8, 8);
    check_knight_board(3, 3);
    check_knight_board(2, 4);
    check_knight_board(3, 2);
}

void performance()
{
    int n, i;
    Profiler p("bfs");
    srand((unsigned int)time(NULL));

    // vary the number of edges
    for(n=1000; n<=4500; n+=100){
        std::cout << "bfs-edges: " << n << " / 4500" << std::endl;
        Operation op = p.createOperation("bfs-edges", n);
        Graph graph;
        graph.nrNodes = 100;
        //initialize the nodes of the graph
        graph.v = (Node**)malloc(graph.nrNodes * sizeof(Node*));
        for(i=0; i<graph.nrNodes; ++i){
            graph.v[i] = (Node*)malloc(sizeof(Node));
            memset(graph.v[i], 0, sizeof(Node));
        }
        generate_random_connected_graph(&graph, n);

        bfs(&graph, graph.v[0], &op);
        free_graph(&graph);
    }

    // vary the number of vertices
    for(n=100; n<=200; n+=10){
        std::cout << "bfs-vertices: " << n << " / 200" << std::endl;
        Operation op = p.createOperation("bfs-vertices", n);
        Graph graph;
        graph.nrNodes = n;
        //initialize the nodes of the graph
        graph.v = (Node**)malloc(graph.nrNodes * sizeof(Node*));
        for(i=0; i<graph.nrNodes; ++i){
            graph.v[i] = (Node*)malloc(sizeof(Node));
            memset(graph.v[i], 0, sizeof(Node));
        }
        generate_random_connected_graph(&graph, 4500);

        bfs(&graph, graph.v[0], &op);
        free_graph(&graph);
    }

    p.showReport();
}
