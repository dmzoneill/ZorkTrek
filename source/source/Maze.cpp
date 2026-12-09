// Copyright (c) David O'Neill

#include "Maze.h"

#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

// Largest width or height accepted by the generator. The game builds a
// 4 by 4 galaxy; 1024 leaves room to grow while the cell array and the
// printed lines stay a modest allocation.
static const int kMaxMazeDimension = 1024;

// Draws the next value from the process-wide generator. The game seeds
// that generator before building a maze, so this must stay rand().
static int NextMazeRand() { return rand(); }

// Reject non-positive or oversized dimensions, then compute the cell
// count in size_t. The product also has to fit in int because the
// generator stores the visit count in an int.
static bool MazeCellCount(int width, int height, size_t *count) {
  if (width <= 0 || height <= 0) {
    return false;
  }
  if (width > kMaxMazeDimension || height > kMaxMazeDimension) {
    return false;
  }

  const size_t wide = static_cast<size_t>(width);
  const size_t high = static_cast<size_t>(height);
  if (wide > SIZE_MAX / high) {
    return false;
  }

  const size_t cells = wide * high;
  if (cells == 0 || cells > static_cast<size_t>(INT_MAX)) {
    return false;
  }

  *count = cells;
  return true;
}

static void MazeFail(const char *message) {
  std::cerr << "BitMaze: " << message << std::endl;
  std::exit(EXIT_FAILURE);
}

/**
 * Constructor.
 * Allocates a zeroed cell array of width * height elements. Dimensions
 * that are non-positive, larger than kMaxMazeDimension, or whose product
 * overflows size_t or int are rejected. A failed allocation is rejected
 * as well.
 *
 * @param width of the maze
 * @param height of the maze
 */

BitMaze::BitMaze(int width, int height) {
  size_t cells = 0;
  if (!MazeCellCount(width, height, &cells)) {
    MazeFail("rejected non-positive or oversized maze dimensions");
  }

  // Element count and element size are passed separately so calloc can
  // reject a byte-size overflow instead of wrapping the product.
  maze_t maze = static_cast<maze_t>(calloc(cells, sizeof(cell_t)));
  if (maze == NULL) {
    MazeFail("maze allocation failed");
  }

  this->CreateMaze(maze, width, height);
  this->PrintMaze(maze, width, height);
  free(maze);
}

/**
 * Destructs the maze
 */

BitMaze::~BitMaze() {
  cout << endl << "          \033[35;2m~Deconstructing Maze\033[0m " << endl;
}

/**
 * Creates a new maze by visiting cells and opening a random wall.
 *
 * @param maze the array maze struct
 * @param width of the maze
 * @param height of the maze
 *
 * @return void
 */

void BitMaze::CreateMaze(maze_t maze, int width, int height) {
  size_t cells = 0;
  if (!MazeCellCount(width, height, &cells)) {
    MazeFail("rejected non-positive or oversized maze dimensions");
  }

  maze_t mp = maze;
  maze_t maze_top = mp + (cells - 1);
  char paths[4];
  int visits = static_cast<int>(cells) - 1;
  int directions;

  while (visits) {
    directions = 0;

    if ((mp - width) >= maze && cell_empty(mp - width))
      paths[directions++] = UP;
    if (mp < maze_top && ((mp - maze + 1) % width) && cell_empty(mp + 1))
      paths[directions++] = RIGHT;
    if ((mp + width) <= maze_top && cell_empty(mp + width))
      paths[directions++] = DOWN;
    if (mp > maze && ((mp - maze) % width) && cell_empty(mp - 1))
      paths[directions++] = LEFT;

    if (directions) {
      visits--;
      directions = static_cast<int>(static_cast<unsigned>(NextMazeRand()) %
                                    static_cast<unsigned>(directions));

      switch (paths[directions]) {
      case UP:
        mp->up = TRUE;
        (mp -= width)->down = TRUE;
        break;
      case RIGHT:
        mp->right = TRUE;
        (++mp)->left = TRUE;
        break;
      case DOWN:
        mp->down = TRUE;
        (mp += width)->up = TRUE;
        break;
      case LEFT:
        mp->left = TRUE;
        (--mp)->right = TRUE;
        break;
      default:
        break;
      }
    } else {
      do {
        if (++mp > maze_top)
          mp = maze;
      } while (cell_empty(mp));
    }
  }
}

/**
 * Once the maze is created, copy each row into the quadrant vector.
 *
 * @param maze the struct array
 * @param width of the maze struct
 * @param height of the maze struct
 *
 * @return void
 */

void BitMaze::PrintMaze(maze_t maze, int width, int height) {
  size_t cells = 0;
  if (!MazeCellCount(width, height, &cells)) {
    MazeFail("rejected non-positive or oversized maze dimensions");
  }

  const size_t wide = static_cast<size_t>(width);
  if (wide > (SIZE_MAX / 2) - 1) {
    MazeFail("rejected oversized maze line");
  }
  const size_t line_bytes = (wide + 1) * 2;
  char *line = static_cast<char *>(calloc(line_bytes, sizeof(char)));
  if (line == NULL) {
    MazeFail("maze line allocation failed");
  }

  int w, h;
  char *lp;

  maze->up = TRUE;
  (maze + (cells - 1))->down = TRUE;

  for (lp = line, w = 0; w < width; w++) {
    *lp++ = '0';
    if ((maze + w)->up)
      *lp++ = ((maze + w)->path) ? '1' : '0';
    else
      *lp++ = '0';
  }
  *lp++ = '0';
  this->quadrantLines.push_back(line);
  for (h = 0; h < height; h++) {
    for (lp = line, w = 0; w < width; w++) {
      if ((maze + w)->left)
        *lp++ = ((maze + w)->path && (maze + w - 1)->path) ? '0' : '1';
      else
        *lp++ = '0';
      *lp++ = ((maze + w)->path) ? '0' : '1';
    }
    *lp++ = '0';
    this->quadrantLines.push_back(line);
    for (lp = line, w = 0; w < width; w++) {
      *lp++ = '0';
      if ((maze + w)->down)
        *lp++ =
            ((maze + w)->path && (h == height - 1 || (maze + w + width)->path))
                ? '0'
                : '1';
      else
        *lp++ = '0';
    }
    *lp++ = '0';
    this->quadrantLines.push_back(line);
    maze += width;
  }
  free(line);
}

/**
 * returns a position in the quadrant vector
 *
 * @param int row
 * @param int col
 *
 * @return char 0 or 1
 */

char BitMaze::getQuandrantLocationVal(int row, int col) {
  string rowVal = this->quadrantLines[row];
  return rowVal[col];
}
