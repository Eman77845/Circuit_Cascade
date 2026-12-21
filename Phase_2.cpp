#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include<cstdlib>
#include <limits>
#include<ctime>
#include <cstdio>
#include<iomanip>
#include<cstring>
#include<cctype>
using namespace std;
// ============================================================================
//  CIRCUIT CASCADE  -  STARTER DATA (constants and tables only, no logic)
//  Paste this above main(). Do not change the values.
// ============================================================================
// ---------- Board ----------

const int ROWS = 8;
const int COLS = 8;
const int CELLS = ROWS * COLS;          // 64

// ---------- Tile types ----------
const int STRAIGHT = 0;
const int CORNER = 1;
const int TEE = 2;                 // T-junction
const int CROSS = 3;
const int SOURCE = 4;                 // fixed
const int BATTERY = 5;                 // fixed
const int TILE_TYPES = 6;
const char TILE_CODE[TILE_TYPES] = { 'I', 'L', 'T', 'X', 'S', 'B' };

// ---------- Directions ----------

const int DIRS = 4;
const int UP = 0, RIGHT = 1, DOWN = 2, LEFT = 3;
const int ROW_STEP[DIRS] = { -1, 0, 1, 0 };
const int COL_STEP[DIRS] = { 0, 1, 0, -1 };
const char DIR_LETTER[DIRS] = { 'U', 'R', 'D', 'L' };

// Open sides of each tile at rotation 0, in the order UP, RIGHT, DOWN, LEFT.
// A tile with rotation rot is open toward dir when BASE_OPEN[type][(dir - rot + 4) % 4] is true.

const bool BASE_OPEN[TILE_TYPES][DIRS] = {
	{ true,  false, true,  false },   // STRAIGHT (rotation 0 = vertical)
	{ true,  true,  false, false },   // CORNER   (rotation 0 = up and right)
	{ true,  true,  true,  false },   // TEE      (rotation 0 = closed on the left)
	{ true,  true,  true,  true },   // CROSS
	{ true,  true,  true,  true },   // SOURCE
	{ true,  true,  true,  true }    // BATTERY
};

// ---------- Random tiles: chance out of 100 for STRAIGHT, CORNER, TEE, CROSS ----------

const int GEN_WEIGHT[4] = { 30, 35, 25, 10 };

// ---------- Rules ----------
const int MAX_STAGES = 10;         // at most 10 cascade stages after one move
const int MAX_MULTIPLIER = 3;          // stage multiplier: 1, 2, then 3 at most
const int POINTS_PER_TILE = 10;
const int POINTS_BATTERY = 100;
const int BONUS_PER_MOVE = 10;         // victory bonus for each move left
const int START_TRIES = 500;        // attempts to build a start board with no circuit

// ---------- Levels ----------

const int LEVELS = 3;
const char LEVEL_NAME[LEVELS][20] = { "First Spark", "Twin Cells", "Power Grid" };
const int LEVEL_MOVES[LEVELS] = { 25, 22, 20 };
const int LEVEL_TARGET[LEVELS] = { 400, 1000, 1800 };
const int LEVEL_HINTS[LEVELS] = { 3, 3, 2 };

// '?' = random tile, 'S' = source, 'B' = battery

const char LEVEL_LAYOUT[LEVELS][ROWS][COLS + 1] = {
	{ "????????", "????????", "????????", "S??????B", "????????", "????????", "????????", "????????" },
	{ "???????B", "????????", "????????", "????????", "S???????", "????????", "????????", "???????B" },
	{ "B??????B", "????????", "????????", "???S????", "????????", "????????", "????????", "???B????" }
};

// ---------- High scores ----------
const int MAX_SCORES = 5;
const int NAME_SIZE = 21;              // 20 characters + '\0'

// ---------- Text input ----------
const int LINE_SIZE = 200;
const int MAX_TOKENS = 6;
const int TOKEN_SIZE = 20;

// ---------- Test boards (for testing only) ----------
// Set DEV_TEST to 1, 2, 3 or 4 to start every level with test board V1 to V4
// instead of random tiles. Set it back to 0 before you submit.
// Each cell is 2 characters: the tile code, then its rotation (0 to 3).
const int DEV_TEST = 0;
const char TEST_BOARD[4][ROWS][2 * COLS + 1] = {
	{ // V1
		"I0I2I2L1T0T1L3X2",
		"T3L2I0L3L3L1T1L1",
		"I1L1I2T1L3X2T2L3",
		"S0I1I1I0I1I1I1B0",
		"L1L1T2X3L2X3L1L2",
		"T0L0I0I0L1T0X1L1",
		"I0L0I2L1L0I0I0I0",
		"L2I1X1T0L0L1I0L0" },
	{ // V2
		"I0I2I2L1T0T1L3X2",
		"T3L2I0L3L3L1T1L1",
		"I1L1I2I1L3X2T2L3",
		"S0I1I1I0I1I1I1B0",
		"L1L1T2X3L2X3L1L2",
		"T0L0I0I0L1T0X1L1",
		"I0L0I2L1L0I0I0I0",
		"L2I1X1T0L0L1I0L0" },
	{ // V3
		"L3T3L3L3I1L3B0L1",
		"I3X3T1X3L1I2I0X3",
		"I3X3L0I1L3I1I0L3",
		"S0I1I1I0I1I1T2T3",
		"I3T1T3L0L1T2I0X1",
		"I1L0T3L2T0I1I0I0",
		"I1L2L1T0I2I3I0X1",
		"T1T1I0T3L2I0B0L1" },
	{ // V4
		"T0L3T0I3L2T1I3B0",
		"L2I3I2L3L2L1T2T2",
		"I3X1L3I0L1I2T2X1",
		"L3L3I2L1I3L0I3L0",
		"S0I1L1T1I0L1I2L3",
		"L1T2I0I2L2I1X1L2",
		"L3I1L3L2L0L3L1L3",
		"T1X2T3T3I1L3L1L2" }
};
const int GRID = 8;
const int CELL_R = 3;
const int CELL_C = 5;
//case 1 source and batteries
const int batteries_x = 3;
const int batteries_y = GRID - 1;
const int level = 0;
const char shapes[6][4][CELL_R][CELL_C] = {
	// Type 0: Straight Wirer
	{
	{ { ' ',' ','|',' ',' ' },{ ' ',' ','|',' ',' ' },{ ' ',' ', '|', ' ', ' ' } }, // 0 deg
	{ { ' ',' ',' ',' ',' ' },{ '-','-','-','-','-' },{ ' ',' ',' ',' ',' ' } }, // 90 deg
	{ { ' ',' ','|',' ',' ' },{ ' ',' ','|',' ',' ' },{ ' ',' ', '|', ' ', ' ' } },// 180 deg
	{ { ' ',' ',' ',' ',' ' },{ '-','-','-','-','-' },{ ' ',' ',' ',' ',' ' } } // 270 deg
	},
	// Type 1: Corner Wire
	{
		{ { ' ',' ','|',' ',' ' },{ ' ',' ','+','-','-' },{ ' ',' ',' ',' ',' ' } }, // Top-Right
		{ { ' ',' ',' ',' ',' ' },{ ' ',' ','+','-','-' },{ ' ',' ','|',' ',' ' } }, // Bottom-Right
		{ { ' ',' ',' ',' ',' ' },{ '-','-','+',' ',' ' },{ ' ',' ','|',' ',' ' } }, // Bottom-Left
		{ { ' ',' ','|',' ',' ' },{ '-','-','+',' ',' ' },{ ' ',' ',' ',' ',' ' } }  // Top-Left
	},
	// type 2: T shape
	{
		{ { ' ',' ','|',' ',' ' },{ ' ',' ','+','-','-' },{ ' ',' ','|',' ',' ' } }, // Top-Right
		{ { ' ',' ',' ',' ',' ' },{ '-','-','+','-','-' },{ ' ',' ','|',' ',' ' } }, // Bottom-Right
		{ { ' ',' ','|',' ',' ' },{ '-','-','+',' ',' ' },{ ' ',' ','|',' ',' ' } }, // Bottom-Left
		{ { ' ',' ','|',' ',' ' },{ '-','-','+','-','-' },{ ' ',' ',' ',' ',' ' } }  // Top-Left
	},
	// Type 3: Junction shape
	{
		{ { ' ',' ','|',' ',' ' },{ '-','-','+','-','-' },{ ' ',' ','|',' ',' ' } }, //Uniform shape
		{ { ' ',' ','|',' ',' ' },{ '-','-','+','-','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','-','+','-','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','-','+','-','-' },{ ' ',' ','|',' ',' ' } }
	},
	// Type 4: Source shape
	{
		{ { ' ',' ','|',' ',' ' },{ '-','[','S',']','-' },{ ' ',' ','|',' ',' ' } }, // 0 deg
		{ { ' ',' ','|',' ',' ' },{ '-','[','S',']','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','[','S',']','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','[','S',']','-' },{ ' ',' ','|',' ',' ' } },
	},
	// Type 5: Battery shape
	{
		{ { ' ',' ','|',' ',' ' },{ '-','[','B',']','-' },{ ' ',' ','|',' ',' ' } }, //0 deg
		{ { ' ',' ','|',' ',' ' },{ '-','[','B',']','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','[','B',']','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','[','B',']','-' },{ ' ',' ','|',' ',' ' } },
	},
};
const char connected_shapes[6][4][CELL_R][CELL_C] = {
	// Type 0: Straight Wirer
	{
	{ { ' ',' ','|',' ',' ' },{ ' ',' ','*',' ',' ' },{ ' ',' ', '|', ' ', ' ' } }, // 0 deg
	{ { ' ',' ',' ',' ',' ' },{ '-','-','*','-','-' },{ ' ',' ',' ',' ',' ' } }, // 90 deg
	{ { ' ',' ','|',' ',' ' },{ ' ',' ','*',' ',' ' },{ ' ',' ', '|', ' ', ' ' } },// 180 deg
	{ { ' ',' ',' ',' ',' ' },{ '-','-','*','-','-' },{ ' ',' ',' ',' ',' ' } } // 270 deg
	},
	// Type 1: Corner Wire
	{
		{ { ' ',' ','|',' ',' ' },{ ' ',' ','*','-','-' },{ ' ',' ',' ',' ',' ' } }, // Top-Right
		{ { ' ',' ',' ',' ',' ' },{ ' ',' ','*','-','-' },{ ' ',' ','|',' ',' ' } }, // Bottom-Right
		{ { ' ',' ',' ',' ',' ' },{ '-','-','*',' ',' ' },{ ' ',' ','|',' ',' ' } }, // Bottom-Left
		{ { ' ',' ','|',' ',' ' },{ '-','-','*',' ',' ' },{ ' ',' ',' ',' ',' ' } }  // Top-Left
	},
	// type 2: T shape
	{
		{ { ' ',' ','|',' ',' ' },{ ' ',' ','*','-','-' },{ ' ',' ','|',' ',' ' } }, // Top-Right
		{ { ' ',' ',' ',' ',' ' },{ '-','-','*','-','-' },{ ' ',' ','|',' ',' ' } }, // Bottom-Right
		{ { ' ',' ','|',' ',' ' },{ '-','-','*',' ',' ' },{ ' ',' ','|',' ',' ' } }, // Bottom-Left
		{ { ' ',' ','|',' ',' ' },{ '-','-','*','-','-' },{ ' ',' ',' ',' ',' ' } }  // Top-Left
	},
	// Type 3: Junction shape
	{
		{ { ' ',' ','|',' ',' ' },{ '-','-','*','-','-' },{ ' ',' ','|',' ',' ' } }, //Uniform shape
		{ { ' ',' ','|',' ',' ' },{ '-','-','*','-','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','-','*','-','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','-','*','-','-' },{ ' ',' ','|',' ',' ' } }
	},
	// Type 4: Source shape
	{
		{ { ' ',' ','|',' ',' ' },{ '-','[','S',']','-' },{ ' ',' ','|',' ',' ' } }, // 0 deg
		{ { ' ',' ','|',' ',' ' },{ '-','[','S',']','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','[','S',']','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','[','S',']','-' },{ ' ',' ','|',' ',' ' } },
	},
	// Type 5: Battery shape
	{
		{ { ' ',' ','|',' ',' ' },{ '-','[','B',']','-' },{ ' ',' ','|',' ',' ' } }, //0 deg
		{ { ' ',' ','|',' ',' ' },{ '-','[','B',']','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','[','B',']','-' },{ ' ',' ','|',' ',' ' } },
		{ { ' ',' ','|',' ',' ' },{ '-','[','B',']','-' },{ ' ',' ','|',' ',' ' } },
	},
};

// color printing
const bool USE_COLOR = true;
const int COLOR_RESET = 0;
const int COLOR_DARK_GREY = 1; // unconnected arm (unpowered wire, or S/B)
const int COLOR_WHITE = 2; // connected unpowered arm & unpowered center
const int COLOR_YELLOW = 3; // powered connected arm & center (no circuit yet)
const int COLOR_RED = 4; // powered unconnected wire arm / error messages
const int COLOR_CYAN = 5; // hints & board row/col numbers
const int COLOR_SOURCE = 6; // S: white on magenta background
const int COLOR_BATT_OFF = 7; // unpowered B: white on blue background
const int COLOR_BATT_ON = 8; // powered B: white on green background
const int COLOR_GREEN = 9; // powered connected wires when circuit is complete
const int COLOR_COUNT = 10;

const char ANSI_CODE[COLOR_COUNT][12] = {
	"\033[0m",
	"\033[0;90m",
	"\033[0;97m",
	"\033[0;93m",
	"\033[0;91m",
	"\033[0;96m",
	"\033[0;97;45m",
	"\033[0;97;44m",
	"\033[0;97;42m",
	"\033[0;92m"
};

// ============== MAIN PROGRAM ==============
int main()
{
	srand((unsigned)time(0));
	cout << setw(70) << setfill('=') << " " << endl;
	cout << setfill(' ');
	cout << setw(15) << "C I R C U T" << setw(15) << "C A S C A D E" << endl;
	cout << setw(35) << "connect the source to bettries." << setw(20) << "Trigger cascades." << endl;
	cout << setw(70) << setfill('=') << " " << endl;
	cout << setfill(' ');
	// ========== D1 - Name input and validation ============
	char name[LINE_SIZE];
	bool validName = false;
	do
	{
		cout << "Enter your name: ";
		if (!cin.getline(name, LINE_SIZE))
		{
			if (cin.eof())
			{
				return 0;
			}
			// Input line was too long for the array
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << "  Invalid name. Use 1 to 20 letters, digits or spaces, with at least one letter." << endl;
			validName = false;
			continue;
		}
		// Finding length of the input
		int length = 0;
		while (name[length] != '\0')
		{
			length++;
		}
		// Finding first non-space character
		int first = 0;
		while (first < length && name[first] == ' ')
		{
			first++;
		}
		// Finding last non-space character
		int last = length - 1;
		while (last >= first && name[last] == ' ')
		{
			last--;
		}
		int cleanLength = last - first + 1;
		// trimmed name must contain 1 to 20 characters
		validName = (cleanLength >= 1 && cleanLength <= 20);
		if (validName)
		{   // trimmed name to the beginning of the array
			for (int i = 0; i < cleanLength; i++)
			{
				name[i] = name[first + i];
			}
			name[cleanLength] = '\0';
			int letterCount = 0;
			// Checking every character in the trimmed name
			for (int i = 0; i < cleanLength; i++)
			{
				char ch = name[i];
				bool isLetter = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
				bool isDigit = (ch >= '0' && ch <= '9');
				bool isSpace = (ch == ' ');
				if (isLetter)
				{
					letterCount++;
				}
				else if (!isDigit && !isSpace)
				{
					validName = false;
				}
			}
			// must contain at least one letter.
			if (letterCount == 0)
			{
				validName = false;
			}
		}
		if (!validName)
		{
			cout << "  Invalid name. Use 1 to 20 letters, digits or spaces, with at least one letter." << endl;
		}
	} while (!validName);
	cout << "Welcome, " << name << "!" << endl << endl;
	// ===== D7 - High-score storage in memory =====
	char high_names[MAX_SCORES][NAME_SIZE] = {};
	int high_scores[MAX_SCORES] = {};
	int high_levels[MAX_SCORES] = {};
	int high_count = 0;
	// ===== D1 - Main menu =====
	bool is_running = true;
	while (is_running) // main menu loop
	{
		int low = 0;
		int high = 3;
		cout << "MAIN MENU" << endl;
		cout << "  1  Play a level" << endl;
		cout << "  2  How to play" << endl;
		cout << "  3  High scores" << endl;
		cout << "  0  Exit" << endl;
		bool is_range = false;
		int val = 0;
		// DUPLICATE 1 of 2: Menu number validation (D1, main menu).
		do
		{
			cout << "Choice: ";
			char choice[LINE_SIZE];
			if (!cin.getline(choice, LINE_SIZE))
			{
				if (cin.eof())
				{
					return 0;
				}
				cin.clear();
				cin.ignore(numeric_limits<streamsize>::max(), '\n');
				cout << "Please type a number." << endl;
				continue;
			}
			// Trim whitespace from beginning and end of choice
			int start = 0;
			while (choice[start] == ' ' || choice[start] == '\t' || choice[start] == '\r')
			{
				start++;
			}
			int end = start;
			while (choice[end] != '\0')
			{
				end++;
			}
			while (end > start && (choice[end - 1] == ' ' || choice[end - 1] == '\t' || choice[end - 1] == '\r'))
			{
				end--;
			}
			int len = end - start;
			// Moving the trim text to the beginning of choice
			for (int i = 0; i < len; i++)
			{
				choice[i] = choice[start + i];
			}
			choice[len] = '\0';
			if (len > 6 || len < 1)
			{
				cout << "Please type a number." << endl;
				continue;
			}
			// praising
			bool valid = true;
			val = 0;
			for (int i = 0; i < len; i++)
			{
				if (choice[i] < '0' || choice[i] > '9') //is digit or not
				{
					valid = false;
					break;
				}
				val = val * 10 + (choice[i] - '0');
			}
			if (!valid)
			{
				cout << "Please type a number." << endl;
				continue;
			}
			if (val > high || val < low)
			{
				cout << "Please choose a number from " << low << " to " << high << "." << endl;
			}
			else
			{
				is_range = true;
			}
		} while (!is_range);
		switch (val)
		{
			// ===== D1 - Level menu =====
		case 1:
		{
			cout << endl << "CHOOSE A LEVEL " << endl;
			for (int i = 0; i < LEVELS; i++)
				cout << "  " << i + 1 << "  " << LEVEL_NAME[i] << "  moves " << LEVEL_MOVES[i] << "  target " << LEVEL_TARGET[i]
				<< "  hints " << LEVEL_HINTS[i] << endl;
			cout << "  0  Back " << endl;
			bool level_is_range = false;
			int level_choice = 0;
			// DUPLICATE 2 of 2: Menu number validation (D1, level menu).
			do
			{
				char level_input[LINE_SIZE];
				cout << "Choice: ";
				if (!cin.getline(level_input, LINE_SIZE))
				{
					if (cin.eof())
					{
						return 0;
					}
					cin.clear();
					cin.ignore(numeric_limits<streamsize>::max(), '\n');
					cout << "  Please type a number." << endl;
					continue;
				}
				// Trim whitespace from the beginning.
				int start = 0;
				while (level_input[start] == ' ' || level_input[start] == '\t' ||
					level_input[start] == '\r')
				{
					start++;
				}
				// Find the end of the input.
				int end = start;
				while (level_input[end] != '\0')
				{
					end++;
				}
				// Trim whitespace from the end
				while (end > start && (level_input[end - 1] == ' ' || level_input[end - 1] == '\t' || level_input[end - 1] == '\r'))
				{
					end--;
				}
				int len = end - start;
				// Moving the trimmed input to the beginning of the array
				for (int i = 0; i < len; i++)
				{
					level_input[i] = level_input[start + i];
				}
				level_input[len] = '\0';
				// Checking that input contains digits only
				bool level_valid = (len > 0 && len <= 6);
				level_choice = 0;
				//praising...
				for (int i = 0; level_valid && i < len; i++)
				{
					if (level_input[i] < '0' || level_input[i] > '9')
					{
						level_valid = false;
						break;
					}
					level_choice = level_choice * 10 + (level_input[i] - '0');
				}
				if (!level_valid)
				{
					cout << "Please type a number." << endl;
				}
				else if (level_choice < 0 || level_choice > LEVELS)
				{
					cout << "  Please choose a number from 0 to " << LEVELS << " . " << endl;
				}
				else
				{
					level_is_range = true;
				}
			} while (!level_is_range);
			if (level_choice == 0)
			{
				cout << endl;
				break;
			}
			else
			{
				// ===== D2 - Start the selected level =====
				level_choice = level_choice - 1;
				int pieceType[ROWS][COLS];
				int pieceRot[ROWS][COLS];
				bool power[ROWS][COLS];
				int powered_tiles = 0;
				int batteries = 1;   // Start above zero to enter the retry loop.
				int tries = 0;
				// Find the source coordinates for the selected level.
				int source_x = -1;
				int source_y = -1;
				// Keep generating boards while at least one battery is powered
				const int testIndex = (DEV_TEST >= 1 && DEV_TEST <= 4) ? DEV_TEST - 1 : 0;
				while (batteries > 0 && tries < START_TRIES)
				{
					tries++;
					source_x = -1;
					source_y = -1;
					for (int i = 0; i < ROWS; i++)
					{
						for (int j = 0; j < COLS; j++)
						{
							// ---------- LOAD TEST BOARD ----------
							if (DEV_TEST >= 1 && DEV_TEST <= 4)
							{
								char tileCode = TEST_BOARD[testIndex][i][2 * j];
								char rotationCode = TEST_BOARD[testIndex][i][2 * j + 1];
								int tileType = 0;
								// Find the tile type using TILE_CODE
								while (tileType < TILE_TYPES && TILE_CODE[tileType] != tileCode)
								{
									tileType++;
								}
								if (tileType == TILE_TYPES)
								{
									cout << "Invalid test board." << endl;
									return 1;
								}
								pieceType[i][j] = tileType;
								pieceRot[i][j] = rotationCode - '0';
							}
							// ---------- GENERATE NORMAL BOARD ----------
							else
							{
								char layoutCell = LEVEL_LAYOUT[level_choice][i][j];
								if (layoutCell == 'S')
								{
									pieceType[i][j] = SOURCE;
									pieceRot[i][j] = 0;
								}
								else if (layoutCell == 'B')
								{
									pieceType[i][j] = BATTERY;
									pieceRot[i][j] = 0;
								}
								else
								{
									// DUPLICATE 1 of 2: Weighted random tile selection (D2 and D6).
									int random_val = rand() % 100;
									if (random_val < GEN_WEIGHT[0])
										pieceType[i][j] = STRAIGHT;
									else if (random_val < GEN_WEIGHT[0] + GEN_WEIGHT[1])
										pieceType[i][j] = CORNER;
									else if (random_val < GEN_WEIGHT[0] + GEN_WEIGHT[1] + GEN_WEIGHT[2])
										pieceType[i][j] = TEE;
									else
										pieceType[i][j] = CROSS;
									pieceRot[i][j] = rand() % 4;
								}
							}
							// Find the source on the actual board
							if (pieceType[i][j] == SOURCE)
							{
								source_x = i;
								source_y = j;
							}
						}
					}
					// ===== D5 - Check the starting board's powered network =====
					// DUPLICATE 1 of 3: Network search (D2, D5 and D7).
					for (int i = 0; i < ROWS; i++)
					{
						for (int j = 0; j < COLS; j++)
						{
							power[i][j] = false;
						}
					}
					batteries = 0;
					powered_tiles = 0;
					if (source_x != -1 && source_y != -1)
					{
						int queuer[CELLS];
						int queuec[CELLS];
						int head = 0;
						int tail = 0;
						power[source_x][source_y] = true;
						queuer[tail] = source_x;
						queuec[tail] = source_y;
						tail++;
						while (head < tail)
						{
							int r = queuer[head];
							int c = queuec[head];
							head++;
							for (int dir = 0; dir < DIRS; dir++)
							{
								int nr = r + ROW_STEP[dir];
								int nc = c + COL_STEP[dir];
								if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS && !power[nr][nc])
								{
									int opposite[DIRS] = { DOWN, LEFT, UP, RIGHT };
									int currentSide = (dir - pieceRot[r][c] + DIRS) % DIRS;
									int nextSide = (opposite[dir] - pieceRot[nr][nc] + DIRS) % DIRS;
									if (BASE_OPEN[pieceType[r][c]][currentSide] && BASE_OPEN[pieceType[nr][nc]][nextSide])
									{
										power[nr][nc] = true;
										queuer[tail] = nr;
										queuec[tail] = nc;
										tail++;
									}
								}
							}
						}
						// Counting powered batteries and powered wire tiles.
						for (int i = 0; i < ROWS; i++)
						{
							for (int j = 0; j < COLS; j++)
							{
								if (power[i][j])
								{
									if (pieceType[i][j] == BATTERY)
										batteries++;
									else if (pieceType[i][j] != SOURCE)
										powered_tiles++;
								}
							}
						}
					}
				}
				if (batteries > 0)
				{
					cout << "Could not create a starting board without a circuit." << endl;
					break;
				}
				else
				{
					// generated board is accepted
					int moves_left = LEVEL_MOVES[level_choice];
					int score = 0;
					int cascade = 0, best_stage = 0;
					int hints_left = LEVEL_HINTS[level_choice];
					bool level_running = true;
					// ===== D3 - Initial level header and board =====
					cout << endl;
					cout << setw(70) << setfill('=') << " " << endl;
					cout << setfill(' ');
					cout << " LEVEL " << level_choice + 1 << " : " << LEVEL_NAME[level_choice] << "         Player : " << name << endl;
					cout << " Moves left: " << moves_left << "/" << LEVEL_MOVES[level_choice] << "     Score: " << score << "/" <<
						LEVEL_TARGET[level_choice] << "   Hints: " << hints_left << endl;
					cout << setw(70) << setfill('=') << " " << endl;
					cout << setfill(' ') << endl;
					// DUPLICATE 1 of 2: Stamp and display the board (D3, initial screen).
					char canvas[ROWS * CELL_R][COLS * CELL_C];
					int color_canvas[ROWS * CELL_R][COLS * CELL_C];
					for (int i = 0; i < ROWS; ++i)
					{
						for (int j = 0; j < COLS; ++j)
						{
							int peice = pieceType[i][j];
							int rot = pieceRot[i][j];
							for (int cr = 0; cr < CELL_R; ++cr)
							{
								for (int cc = 0; cc < CELL_C; ++cc)
								{
									if (power[i][j] == true)
									{
										canvas[i * CELL_R + cr][j * CELL_C + cc] = connected_shapes[peice][rot][cr][cc];
									}
									else
									{
										canvas[i * CELL_R + cr][j * CELL_C + cc] = shapes[peice][rot][cr][cc];
									}
								}
							}
						}
					}
					// Fill color canvas (initial board has no circuit yet -> yellow)
					for (int i = 0; i < ROWS * CELL_R; ++i)
					{
						for (int j = 0; j < COLS * CELL_C; ++j)
						{
							color_canvas[i][j] = COLOR_RESET;
						}
					}
					for (int i = 0; i < ROWS; ++i)
					{
						for (int j = 0; j < COLS; ++j)
						{
							int type = pieceType[i][j];
							bool powered = power[i][j];
							bool is_fixed = (type == SOURCE || type == BATTERY);
							int side_cols[DIRS];
							int opposite[DIRS] = { DOWN, LEFT, UP, RIGHT };
							for (int dir = 0; dir < DIRS; ++dir)
							{
								int nr = i + ROW_STEP[dir];
								int nc = j + COL_STEP[dir];
								bool conn = false;
								if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS)
								{
									int currentSide = (dir - pieceRot[i][j] + DIRS) % DIRS;
									int nextSide = (opposite[dir] - pieceRot[nr][nc] + DIRS) % DIRS;
									if (BASE_OPEN[pieceType[i][j]][currentSide] && BASE_OPEN[pieceType[nr][nc]][nextSide])
									{
										conn = true;
									}
								}
								if (conn)
								{
									side_cols[dir] = powered ? COLOR_YELLOW : COLOR_WHITE;
								}
								else
								{
									side_cols[dir] = (powered && !is_fixed) ? COLOR_RED : COLOR_DARK_GREY;
								}
							}
							int center_col;
							if (type == BATTERY)
							{
								center_col = powered ? COLOR_BATT_ON : COLOR_BATT_OFF;
							}
							else if (type == SOURCE)
							{
								center_col = COLOR_SOURCE;
							}
							else
							{
								center_col = powered ? COLOR_YELLOW : COLOR_WHITE;
							}
							int base_r = i * CELL_R;
							int base_c = j * CELL_C;
							color_canvas[base_r + 0][base_c + 2] = side_cols[UP];
							color_canvas[base_r + 2][base_c + 2] = side_cols[DOWN];
							color_canvas[base_r + 1][base_c + 0] = side_cols[LEFT];
							color_canvas[base_r + 1][base_c + 1] = side_cols[LEFT];
							color_canvas[base_r + 1][base_c + 2] = center_col;
							color_canvas[base_r + 1][base_c + 3] = side_cols[RIGHT];
							color_canvas[base_r + 1][base_c + 4] = side_cols[RIGHT];
						}
					}
					for (int i = 0; i < COLS; ++i)
					{
						if (i == 0)
						{
							cout << setw(7) << "";
						}
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_CYAN];
						}
						cout << left << setw(CELL_C) << i + 1;
					}
					if (USE_COLOR)
					{
						cout << ANSI_CODE[COLOR_RESET];
					}
					cout << endl;
					for (int i = 0; i < ROWS * CELL_R; ++i)
					{
						// Left row number
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_CYAN];
						}
						if (i % CELL_R == 1)
						{
							cout << right << setw(3) << (i / CELL_R) + 1 << "  ";
						}
						else
						{
							cout << setw(5) << " ";
						}
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_RESET];
						}
						// Print one complete canvas row
						for (int j = 0; j < COLS * CELL_C; ++j)
						{
							if (USE_COLOR && color_canvas[i][j] >= 0 && color_canvas[i][j] < COLOR_COUNT)
							{
								cout << ANSI_CODE[color_canvas[i][j]];
							}
							cout << canvas[i][j];
							if (USE_COLOR)
							{
								cout << ANSI_CODE[COLOR_RESET];
							}
						}
						// Right row number
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_CYAN];
						}
						if (i % CELL_R == 1)
						{
							cout << right << setw(3) << (i / CELL_R) + 1 << "  ";
						}
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_RESET];
						}
						cout << endl;
					}
					if (USE_COLOR)
					{
						cout << ANSI_CODE[COLOR_CYAN];
					}
					for (int i = 0; i < COLS; ++i)
					{
						if (i == 0)
						{
							cout << setw(7) << "";
						}
						cout << left << setw(CELL_C) << i + 1;
					}
					if (USE_COLOR)
					{
						cout << ANSI_CODE[COLOR_RESET];
					}
					cout << endl << endl;
					if (USE_COLOR)
					{
						cout << ANSI_CODE[COLOR_WHITE];
					}
					cout << "OK. Build a path from S to a battery B." << endl << endl;
					if (USE_COLOR)
					{
						cout << ANSI_CODE[COLOR_RESET];
					}
					// ===== LEVEL GAMEPLAY LOOP =====
					while (moves_left > 0 && score < LEVEL_TARGET[level_choice] && level_running)
					{
						// ===== D4 - Read and validate commands =====
						char message[LINE_SIZE] = {};
						message[0] = '\0';
						int msg_color = COLOR_WHITE;
						char command[LINE_SIZE];
						char tokens[MAX_TOKENS][TOKEN_SIZE];
						bool valid = false;
						bool tokenError = false;
						bool show_hint = false;
						bool made_move = false;
						bool input_ok = true;
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_WHITE];
						}
						cout << "Commands: R row col | S row col U/D/L/R | H = hint | HELP | Q = quit" << endl;
						cout << "> ";
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_RESET];
						}
						if (!cin.getline(command, LINE_SIZE))
						{
							if (cin.eof())
							{
								return 0;
							}
							cin.clear();
							cin.ignore(numeric_limits<streamsize>::max(), '\n');
							snprintf(message, LINE_SIZE, "Input too long.");
							msg_color = COLOR_RED;
							input_ok = false;
						}
						if (input_ok)
						{
							// Tokenization
							int token_count = 0;
							int i = 0;
							while (command[i] != '\0')
							{
								while (command[i] == ' ' || command[i] == '\t' || command[i] == '\r')
								{
									i++;
								}
								if (command[i] == '\0') // only spaces
									break;
								if (token_count >= MAX_TOKENS)
								{
									tokenError = true;
									break;
								}
								int char_pos = 0;
								while (command[i] != '\0' && command[i] != ' ' && command[i] != '\t' && command[i] != '\r')
								{
									if (char_pos < TOKEN_SIZE - 1)
									{
										tokens[token_count][char_pos] = command[i];
										char_pos++;
									}
									else
									{
										tokenError = true;
									}
									i++;
								}
								tokens[token_count][char_pos] = '\0';
								token_count++;
							}
							if (tokenError || token_count == 0)
							{
								snprintf(message, LINE_SIZE, "%s", tokenError ? " Unknown command. Type HELP for the list." : " Type a command. HELP shows the list.");
								msg_color = COLOR_RED;
							}
							else
							{
								// Convert tokens to uppercase
								for (int i = 0; i < token_count; i++)
								{
									for (int j = 0; tokens[i][j] != '\0'; j++)
									{
										tokens[i][j] = toupper((unsigned char)tokens[i][j]);
									}
								}
								// ---------- ROTATE AND SWAP ----------
								if (strcmp(tokens[0], "ROTATE") == 0 || strcmp(tokens[0], "R") == 0 || strcmp(tokens[0], "SWAP") == 0 || strcmp(tokens[0], "S") == 0)
								{
									bool is_rotate = (strcmp(tokens[0], "ROTATE") == 0 || strcmp(tokens[0], "R") == 0);
									int r_in = -1, c_in = -1;
									int dir = -1;
									// ---------- CHECK NUMBER OF TOKENS ----------
									valid = (token_count == (is_rotate ? 3 : 4));
									// ---------- CHECK NUMBERS ----------
									if (valid)
									{
										for (int i = 1; i <= 2; i++)
										{
											int result = 0;
											if (tokens[i][0] == '\0')
											{
												valid = false;
												break;
											}
											for (int j = 0; tokens[i][j] != '\0'; j++) //checking if row and col are valid
											{
												if (tokens[i][j] < '0' || tokens[i][j] > '9' || j >= 7) //j>=7 means more than 6 characters 000000
												{
													valid = false;
													break;
												}
												result = result * 10 + (tokens[i][j] - '0');
											}
											if (!valid)
												break;
											if (i == 1)
												r_in = result;
											else
												c_in = result;
										}
									}
									// ---------- CHECK DIRECTION ----------
									if (valid && !is_rotate)
									{
										if (strcmp(tokens[3], "UP") == 0 || strcmp(tokens[3], "U") == 0)
											dir = UP;
										else if (strcmp(tokens[3], "RIGHT") == 0 || strcmp(tokens[3], "R") == 0)
											dir = RIGHT;
										else if (strcmp(tokens[3], "DOWN") == 0 || strcmp(tokens[3], "D") == 0)
											dir = DOWN;
										else if (strcmp(tokens[3], "LEFT") == 0 || strcmp(tokens[3], "L") == 0)
											dir = LEFT;
										if (dir == -1)
											valid = false;
									}
									// ---------- INVALID COMMAND FORMAT ----------
									if (!valid)
									{
										if (is_rotate)
											snprintf(message, LINE_SIZE, " Usage: R row col   (example: R 4 2)");
										else
											snprintf(message, LINE_SIZE, " Usage: S row col U/D/L/R   (example: S 4 2 R)");
										msg_color = COLOR_RED;
									}
									else
									{
										int row = r_in - 1;
										int col = c_in - 1;
										// ---------- ROTATE ----------
										if (is_rotate)
										{
											if (row < 0 || row >= ROWS || col < 0 || col >= COLS)
											{
												snprintf(message, LINE_SIZE, "Row and Columns must be 1 to 8");
												msg_color = COLOR_RED;
											}
											else if (pieceType[row][col] == SOURCE || pieceType[row][col] == BATTERY)
											{
												snprintf(message, LINE_SIZE, "That tile is fixed and cannot be rotated.");
												msg_color = COLOR_RED;
											}
											else if (pieceType[row][col] == CROSS)
											{
												snprintf(message, LINE_SIZE, " A cross looks the same in every direction. Rotating it changes nothing.");
												msg_color = COLOR_RED;
											}
											else
											{
												pieceRot[row][col] = (pieceRot[row][col] + 1) % 4;
												snprintf(message, LINE_SIZE, " OK. Rotated row %d, column %d.", row + 1, col + 1);
												msg_color = COLOR_WHITE;
												made_move = true;
											}
										}
										// ---------- SWAP ----------
										else
										{
											int nr = row + ROW_STEP[dir];
											int nc = col + COL_STEP[dir];
											if (row < 0 || row >= ROWS || col < 0 || col >= COLS || nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS)
											{
												snprintf(message, LINE_SIZE, "Both tiles must be on the board.");
												msg_color = COLOR_RED;
											}
											else if (pieceType[row][col] == pieceType[nr][nc] && (pieceType[row][col] == CROSS || pieceRot[row][col] == pieceRot[nr][nc] ||
												(pieceType[row][col] == STRAIGHT && pieceRot[row][col] % 2 == pieceRot[nr][nc] % 2)))
											{
												snprintf(message, LINE_SIZE, " The two tiles are identical. Swapping changes nothing.");
												msg_color = COLOR_RED;
											}
											else if (pieceType[row][col] == SOURCE || pieceType[row][col] == BATTERY || pieceType[nr][nc] == SOURCE || pieceType[nr][nc] == BATTERY)
											{
												snprintf(message, LINE_SIZE, "Fixed tiles (S and B) cannot be swapped");
												msg_color = COLOR_RED;
											}
											else
											{
												int temp = pieceType[row][col];
												pieceType[row][col] = pieceType[nr][nc];
												pieceType[nr][nc] = temp;
												temp = pieceRot[row][col];
												pieceRot[row][col] = pieceRot[nr][nc];
												pieceRot[nr][nc] = temp;
												snprintf(message, LINE_SIZE, " OK. Swapped row %d, column %d with its neighbour %c.", row + 1, col + 1, DIR_LETTER[dir]);
												msg_color = COLOR_WHITE;
												made_move = true;
											}
										}
									}
									if (made_move)
									{
										moves_left--;
									}
								}
								// ---------- HINT ----------
								else if (strcmp(tokens[0], "H") == 0 || strcmp(tokens[0], "HINT") == 0)
								{
									if (hints_left <= 0)
									{
										snprintf(message, LINE_SIZE, " No hints left in this level.");
										msg_color = COLOR_RED;
									}
									else
									{
										show_hint = true;
										hints_left--;
									}
								}
								// ---------- HELP ----------
								else if (strcmp(tokens[0], "HELP") == 0)
								{
									snprintf(message, LINE_SIZE, "OK. Back to the game.");
									msg_color = COLOR_WHITE;
									cout << endl << "COMMANDS (capital or small letters both work)" << endl;
									cout << "R row col      Rotate a tile a quarter turn clockwise. Example: R 4 2" << endl;
									cout << "S row col dir  Swap a tile with its neighbour U, D, L or R. Example: S 4 2 R" << endl;
									cout << "H              Hint: suggests a good move (limited, does not use a move)" << endl;
									cout << "HELP           Show this list" << endl;
									cout << "Q              Quit the level (asks to confirm)" << endl << endl;
									cout << "SYMBOLS" << endl;
									cout << "S              = source (energy starts here)" << endl;
									cout << "B              = battery (connect it to score)" << endl;
									cout << "| and -        = straight wire" << endl;
									cout << "+              = corner, T-junction or cross" << endl;
									cout << "*              = powered wire" << endl << endl;
									cout << "Yellow = powered. White = connected, no power. Red arm = powered but leads nowhere." << endl;
									cout << "Green = Circuit is connecting a BATTERY to the SOURCE." << endl;
									cout << "Two tiles connect only when BOTH have an arm on the side they share." << endl;
									cout << "Press ENTER to continue...";
									char pause_line[LINE_SIZE];
									if (!cin.getline(pause_line, LINE_SIZE))
									{
										if (cin.eof())
										{
											return 0;
										}
										cin.clear();
										cin.ignore(numeric_limits<streamsize>::max(), '\n');
									}
								}
								// ---------- QUIT ----------
								else if (strcmp(tokens[0], "Q") == 0 || strcmp(tokens[0], "QUIT") == 0)
								{
									char answer[LINE_SIZE];
									cout << " Quit this level? Your score will not be saved. (Y/N): ";
									if (!cin.getline(answer, LINE_SIZE))
									{
										if (cin.eof())
										{
											return 0;
										}
										cin.clear();
										cin.ignore(numeric_limits<streamsize>::max(), '\n');
										answer[0] = '\0';
									}
									// Trim whitespace from answer
									int a_start = 0;
									while (answer[a_start] == ' ' || answer[a_start] == '\t' || answer[a_start] == '\r')
									{
										a_start++;
									}
									int a_end = a_start;
									while (answer[a_end] != '\0')
									{
										a_end++;
									}
									while (a_end > a_start && (answer[a_end - 1] == ' ' || answer[a_end - 1] == '\t' || answer[a_end - 1] == '\r'))
									{
										a_end--;
									}
									int a_len = a_end - a_start;
									for (int k = 0; k < a_len; k++)
									{
										answer[k] = answer[a_start + k];
									}
									answer[a_len] = '\0';
									// Convert answer to uppercase
									for (int i = 0; answer[i] != '\0'; i++)
									{
										answer[i] = toupper((unsigned char)answer[i]);
									}
									if (strcmp(answer, "Y") == 0 || strcmp(answer, "YES") == 0)
									{
										level_running = false;
										break;
									}
									else
									{
										snprintf(message, LINE_SIZE, "OK. Back to the game.");
										msg_color = COLOR_WHITE;
									}
								}
								// ---------- UNKNOWN COMMAND ----------
								else
								{
									snprintf(message, LINE_SIZE, " Unknown command. Type HELP for the list.");
									msg_color = COLOR_RED;
								}
							}
						}
						// ===== D6 - Circuits, cascades and scoring =====
						int stage = 0;
						// ---------- POWER CHECKING AND CASCADES ----------
						if (made_move)
						{
							int source_x = -1, source_y = -1;
							for (int i = 0; i < ROWS; i++)
							{
								for (int j = 0; j < COLS; j++)
								{
									if (pieceType[i][j] == SOURCE)
									{
										source_x = i;
										source_y = j;
									}
								}
							}
							while (true)
							{
								// ===== D5 - Check the powered network after a move =====
								// DUPLICATE 2 of 3: Network search (D2, D5 and D7).
								for (int i = 0; i < ROWS; i++)
								{
									for (int j = 0; j < COLS; j++)
									{
										power[i][j] = false;
									}
								}
								batteries = 0;
								powered_tiles = 0;
								if (source_x != -1 && source_y != -1)
								{
									int queuer[CELLS], queuec[CELLS];
									int head = 0, tail = 0;
									queuer[tail] = source_x;
									queuec[tail] = source_y;
									power[source_x][source_y] = true;
									tail++;
									while (head < tail)
									{
										int r = queuer[head];
										int c = queuec[head];
										head++;
										int curr_piece = pieceType[r][c];
										int curr_rot = pieceRot[r][c];
										for (int dir = 0; dir < DIRS; dir++)
										{
											int nr = r + ROW_STEP[dir];
											int nc = c + COL_STEP[dir];
											if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS && !power[nr][nc])
											{
												int next_piece = pieceType[nr][nc];
												int next_rot = pieceRot[nr][nc];
												int opposite_dir = (dir + 2) % DIRS;
												int currentSide = (dir - curr_rot + DIRS) % DIRS;
												int nextSide = (opposite_dir - next_rot + DIRS) % DIRS;
												if (BASE_OPEN[curr_piece][currentSide] && BASE_OPEN[next_piece][nextSide])
												{
													power[nr][nc] = true;
													queuer[tail] = nr;
													queuec[tail] = nc;
													tail++;
												}
											}
										}
									}
									for (int i = 0; i < ROWS; i++)
									{
										for (int j = 0; j < COLS; j++)
										{
											if (pieceType[i][j] == BATTERY && power[i][j])
											{
												batteries++;
											}
										}
									}
									powered_tiles = tail - 1 - batteries;
								}
								// End the cascade if no battery is powered or the maximum number of stages is reached
								if (batteries == 0 || stage >= MAX_STAGES)
								{
									break;
								}
								// ---------- STAGE AND SCORE ----------
								stage++;
								int multiplier;
								if (stage > MAX_MULTIPLIER)
								{
									multiplier = MAX_MULTIPLIER;
								}
								else
								{
									multiplier = stage;
								}
								int stage_points = powered_tiles * POINTS_PER_TILE * multiplier + batteries * POINTS_BATTERY;
								score += stage_points;
								if (stage_points > best_stage)
								{
									best_stage = stage_points;
								}
								if (stage >= 2)
								{
									cascade++;
								}
								// ---------- PRINT CIRCUIT BOARD (GREEN) AND CASCADE RESULTS ----------
								if (stage == 1)
								{
									cout << endl;
									// Stamp the completed circuit before replacing wires
									for (int i = 0; i < ROWS; i++)
									{
										for (int j = 0; j < COLS; j++)
										{
											int peice = pieceType[i][j];
											int rot = pieceRot[i][j];
											for (int cr = 0; cr < CELL_R; cr++)
											{
												for (int cc = 0; cc < CELL_C; cc++)
												{
													if (power[i][j] == true)
													{
														canvas[i * CELL_R + cr][j * CELL_C + cc] = connected_shapes[peice][rot][cr][cc];
													}
													else
													{
														canvas[i * CELL_R + cr][j * CELL_C + cc] = shapes[peice][rot][cr][cc];
													}
												}
											}
										}
									}
									// Fill color canvas (circuit complete -> green)
									for (int i = 0; i < ROWS * CELL_R; ++i)
									{
										for (int j = 0; j < COLS * CELL_C; ++j)
										{
											color_canvas[i][j] = COLOR_RESET;
										}
									}
									for (int i = 0; i < ROWS; ++i)
									{
										for (int j = 0; j < COLS; ++j)
										{
											int type = pieceType[i][j];
											bool powered = power[i][j];
											bool is_fixed = (type == SOURCE || type == BATTERY);
											int side_cols[DIRS];
											int opposite[DIRS] = { DOWN, LEFT, UP, RIGHT };
											for (int dir = 0; dir < DIRS; ++dir)
											{
												int nr = i + ROW_STEP[dir];
												int nc = j + COL_STEP[dir];
												bool conn = false;
												if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS)
												{
													int currentSide = (dir - pieceRot[i][j] + DIRS) % DIRS;
													int nextSide = (opposite[dir] - pieceRot[nr][nc] + DIRS) % DIRS;
													if (BASE_OPEN[pieceType[i][j]][currentSide] && BASE_OPEN[pieceType[nr][nc]][nextSide])
													{
														conn = true;
													}
												}
												if (conn)
												{
													side_cols[dir] = powered ? COLOR_GREEN : COLOR_WHITE;
												}
												else
												{
													side_cols[dir] = (powered && !is_fixed) ? COLOR_RED : COLOR_DARK_GREY;
												}
											}
											int center_col;
											if (type == BATTERY)
											{
												center_col = powered ? COLOR_BATT_ON : COLOR_BATT_OFF;
											}
											else if (type == SOURCE)
											{
												center_col = COLOR_SOURCE;
											}
											else
											{
												center_col = powered ? COLOR_GREEN : COLOR_WHITE;
											}
											int base_r = i * CELL_R;
											int base_c = j * CELL_C;
											color_canvas[base_r + 0][base_c + 2] = side_cols[UP];
											color_canvas[base_r + 2][base_c + 2] = side_cols[DOWN];
											color_canvas[base_r + 1][base_c + 0] = side_cols[LEFT];
											color_canvas[base_r + 1][base_c + 1] = side_cols[LEFT];
											color_canvas[base_r + 1][base_c + 2] = center_col;
											color_canvas[base_r + 1][base_c + 3] = side_cols[RIGHT];
											color_canvas[base_r + 1][base_c + 4] = side_cols[RIGHT];
										}
									}
									for (int i = 0; i < COLS; i++)
									{
										if (i == 0)
										{
											cout << setw(7) << "";
										}
										if (USE_COLOR)
										{
											cout << ANSI_CODE[COLOR_CYAN];
										}
										cout << left << setw(CELL_C) << i + 1;
									}
									if (USE_COLOR)
									{
										cout << ANSI_CODE[COLOR_RESET];
									}
									cout << endl;
									for (int i = 0; i < ROWS * CELL_R; i++)
									{
										if (USE_COLOR)
										{
											cout << ANSI_CODE[COLOR_CYAN];
										}
										if (i % CELL_R == 1)
										{
											cout << right << setw(3) << (i / CELL_R) + 1 << "  ";
										}
										else
										{
											cout << setw(5) << " ";
										}
										if (USE_COLOR)
										{
											cout << ANSI_CODE[COLOR_RESET];
										}
										for (int j = 0; j < COLS * CELL_C; j++)
										{
											if (USE_COLOR && color_canvas[i][j] >= 0 && color_canvas[i][j] < COLOR_COUNT)
											{
												cout << ANSI_CODE[color_canvas[i][j]];
											}
											cout << canvas[i][j];
											if (USE_COLOR)
											{
												cout << ANSI_CODE[COLOR_RESET];
											}
										}
										if (USE_COLOR)
										{
											cout << ANSI_CODE[COLOR_CYAN];
										}
										if (i % CELL_R == 1)
										{
											cout << right << setw(3) << (i / CELL_R) + 1 << "  ";
										}
										if (USE_COLOR)
										{
											cout << ANSI_CODE[COLOR_RESET];
										}
										cout << endl;
									}
									if (USE_COLOR)
									{
										cout << ANSI_CODE[COLOR_CYAN];
									}
									for (int i = 0; i < COLS; i++)
									{
										if (i == 0)
										{
											cout << setw(7) << "";
										}
										cout << left << setw(CELL_C) << i + 1;
									}
									if (USE_COLOR)
									{
										cout << ANSI_CODE[COLOR_RESET];
									}
									cout << endl;
									if (USE_COLOR)
									{
										cout << ANSI_CODE[COLOR_GREEN];
									}
									cout << endl << "  CIRCUIT! Stage 1: ";
								}
								else
								{
									if (USE_COLOR)
									{
										cout << ANSI_CODE[COLOR_CYAN];
									}
									cout << "  CASCADE! Stage " << stage << ": ";
								}
								cout << powered_tiles << " tiles x " << POINTS_PER_TILE << " x" << multiplier << " + " << batteries;
								if (batteries == 1)
								{
									cout << " battery x ";
								}
								else
								{
									cout << " batteries x ";
								}
								cout << POINTS_BATTERY << " = " << stage_points << " points" << endl;
								if (USE_COLOR)
								{
									cout << ANSI_CODE[COLOR_RESET];
								}
								// ---------- REPLACE POWERED WIRE TILES ----------
								for (int i = 0; i < ROWS; i++)
								{
									for (int j = 0; j < COLS; j++)
									{
										if (power[i][j] && pieceType[i][j] != SOURCE && pieceType[i][j] != BATTERY)
										{
											// DUPLICATE 2 of 2: Weighted random tile selection (D2 and D6).
											int random_val = rand() % 100;
											if (random_val < GEN_WEIGHT[0])
											{
												pieceType[i][j] = STRAIGHT;
											}
											else if (random_val < GEN_WEIGHT[0] + GEN_WEIGHT[1])
											{
												pieceType[i][j] = CORNER;
											}
											else if (random_val < GEN_WEIGHT[0] + GEN_WEIGHT[1] + GEN_WEIGHT[2])
											{
												pieceType[i][j] = TEE;
											}
											else
											{
												pieceType[i][j] = CROSS;
											}
											pieceRot[i][j] = rand() % 4;
										}
									}
								}
							}
						}
						if (made_move && stage == 0) 
							strcat(message, " No circuit yet.");
						// ===== D3 - Updated level header and board =====
						cout << endl;
						cout << setw(70) << setfill('=') << " " << endl;
						cout << setfill(' ');
						cout << " LEVEL " << level_choice + 1 << " : " << LEVEL_NAME[level_choice] << "         Player : " << name << endl;
						cout << " Moves left: " << moves_left << "/" << LEVEL_MOVES[level_choice] << "     Score: " << score << "/" <<
							LEVEL_TARGET[level_choice] << "   Hints: " << hints_left << endl;
						cout << setw(70) << setfill('=') << " " << endl;
						cout << setfill(' ') << endl;
						// DUPLICATE 2 of 2: Stamp and display the board (D3, updated screen).
						for (int i = 0; i < ROWS; i++)
						{
							for (int j = 0; j < COLS; j++)
							{
								int peice = pieceType[i][j];
								int rot = pieceRot[i][j];
								for (int cr = 0; cr < CELL_R; cr++)
								{
									for (int cc = 0; cc < CELL_C; cc++)
									{
										if (power[i][j] == true)
										{
											canvas[i * CELL_R + cr][j * CELL_C + cc] = connected_shapes[peice][rot][cr][cc];
										}
										else
										{
											canvas[i * CELL_R + cr][j * CELL_C + cc] = shapes[peice][rot][cr][cc];
										}
									}
								}
							}
						}
						// Fill color canvas (updated board -> yellow for powered wires)
						for (int i = 0; i < ROWS * CELL_R; ++i)
						{
							for (int j = 0; j < COLS * CELL_C; ++j)
							{
								color_canvas[i][j] = COLOR_RESET;
							}
						}
						for (int i = 0; i < ROWS; ++i)
						{
							for (int j = 0; j < COLS; ++j)
							{
								int type = pieceType[i][j];
								bool powered = power[i][j];
								bool is_fixed = (type == SOURCE || type == BATTERY);
								int side_cols[DIRS];
								int opposite[DIRS] = { DOWN, LEFT, UP, RIGHT };
								for (int dir = 0; dir < DIRS; ++dir)
								{
									int nr = i + ROW_STEP[dir];
									int nc = j + COL_STEP[dir];
									bool conn = false;
									if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS)
									{
										int currentSide = (dir - pieceRot[i][j] + DIRS) % DIRS;
										int nextSide = (opposite[dir] - pieceRot[nr][nc] + DIRS) % DIRS;
										if (BASE_OPEN[pieceType[i][j]][currentSide] && BASE_OPEN[pieceType[nr][nc]][nextSide])
										{
											conn = true;
										}
									}
									if (conn)
									{
										side_cols[dir] = powered ? COLOR_YELLOW : COLOR_WHITE;
									}
									else
									{
										side_cols[dir] = (powered && !is_fixed) ? COLOR_RED : COLOR_DARK_GREY;
									}
								}
								int center_col;
								if (type == BATTERY)
								{
									center_col = powered ? COLOR_BATT_ON : COLOR_BATT_OFF;
								}
								else if (type == SOURCE)
								{
									center_col = COLOR_SOURCE;
								}
								else
								{
									center_col = powered ? COLOR_YELLOW : COLOR_WHITE;
								}
								int base_r = i * CELL_R;
								int base_c = j * CELL_C;
								color_canvas[base_r + 0][base_c + 2] = side_cols[UP];
								color_canvas[base_r + 2][base_c + 2] = side_cols[DOWN];
								color_canvas[base_r + 1][base_c + 0] = side_cols[LEFT];
								color_canvas[base_r + 1][base_c + 1] = side_cols[LEFT];
								color_canvas[base_r + 1][base_c + 2] = center_col;
								color_canvas[base_r + 1][base_c + 3] = side_cols[RIGHT];
								color_canvas[base_r + 1][base_c + 4] = side_cols[RIGHT];
							}
						}
						for (int i = 0; i < COLS; i++)
						{
							if (i == 0)
							{
								cout << setw(7) << "";
							}
							if (USE_COLOR)
							{
								cout << ANSI_CODE[COLOR_CYAN];
							}
							cout << left << setw(CELL_C) << i + 1;
						}
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_RESET];
						}
						cout << endl;
						// Print the canvas
						for (int i = 0; i < ROWS * CELL_R; i++)
						{
							// Left row indexes
							if (USE_COLOR)
							{
								cout << ANSI_CODE[COLOR_CYAN];
							}
							if (i % CELL_R == 1)
							{
								cout << right << setw(3) << (i / CELL_R) + 1 << "  ";
							}
							else
							{
								cout << setw(5) << " ";
							}
							if (USE_COLOR)
							{
								cout << ANSI_CODE[COLOR_RESET];
							}
							// Main canvas row
							for (int j = 0; j < COLS * CELL_C; j++)
							{
								if (USE_COLOR && color_canvas[i][j] >= 0 && color_canvas[i][j] < COLOR_COUNT)
								{
									cout << ANSI_CODE[color_canvas[i][j]];
								}
								cout << canvas[i][j];
								if (USE_COLOR)
								{
									cout << ANSI_CODE[COLOR_RESET];
								}
							}
							// Right row indexes
							if (USE_COLOR)
							{
								cout << ANSI_CODE[COLOR_CYAN];
							}
							if (i % CELL_R == 1)
							{
								cout << right << setw(3) << (i / CELL_R) + 1 << "  ";
							}
							if (USE_COLOR)
							{
								cout << ANSI_CODE[COLOR_RESET];
							}
							cout << endl;
						}
						// Bottom column indexes
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_CYAN];
						}
						for (int i = 0; i < COLS; i++)
						{
							if (i == 0)
							{
								cout << setw(7) << "";
							}
							cout << left << setw(CELL_C) << i + 1;
						}
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_RESET];
						}
						cout << endl;
						if (message[0] != '\0')
						{
							if (USE_COLOR && msg_color >= 0 && msg_color < COLOR_COUNT)
							{
								cout << ANSI_CODE[msg_color];
							}
							cout << endl << message << endl << endl;
							if (USE_COLOR)
							{
								cout << ANSI_CODE[COLOR_RESET];
							}
						}
						// ===== D7 - Hint search on a copy of the board =====
						if (show_hint)
						{
							int copyType[ROWS][COLS];
							int copyRot[ROWS][COLS];
							int best_score = -1;
							int rbest_row = -1, rbest_col = -1, rbest_powered = 0;
							int sbest_row = -1, sbest_col = -1;
							int sbest_swap = -1, sbest_powered = 0;
							bool found_hint = false;
							bool is_swap_best = false;
							bool circuit = false;
							int source_x = -1, source_y = -1;
							for (int i = 0; i < ROWS; i++)
							{
								for (int j = 0; j < COLS; j++)
								{
									if (pieceType[i][j] == SOURCE)
									{
										source_x = i;
										source_y = j;
									}
								}
							}
							// pass 0 = original board
							// pass 1 = test rotations
							// pass 2 = test swaps
							for (int pass = 0; pass < 3; pass++)
							{
								for (int i = 0; i < ROWS; i++)
								{
									for (int j = 0; j < COLS; j++)
									{
										// Check the original board only once
										if (pass == 0 && (i != 0 || j != 0))
											continue;
										// Skip fixed tiles when testing moves
										if (pass != 0 && (pieceType[i][j] == SOURCE || pieceType[i][j] == BATTERY))
											continue;
										// Skip cross rotations since rotating a cross changes nothing
										if (pass == 1 && pieceType[i][j] == CROSS)
											continue;
										int direction_count = (pass == 2) ? DIRS : 1;
										for (int dir = 0; dir < direction_count; dir++)
										{
											int nr = i, nc = j;
											// Check the neighboring tile for swaps
											if (pass == 2)
											{
												nr = i + ROW_STEP[dir];
												nc = j + COL_STEP[dir];
												if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS)
													continue;
												if (pieceType[nr][nc] == SOURCE || pieceType[nr][nc] == BATTERY)
													continue;
												if (pieceType[i][j] == pieceType[nr][nc] && (pieceType[i][j] == CROSS || pieceRot[i][j] == pieceRot[nr][nc] ||
													(pieceType[i][j] == STRAIGHT && pieceRot[i][j] % 2 == pieceRot[nr][nc] % 2)))
													continue;
											}
											// Copy the real board
											for (int r = 0; r < ROWS; r++)
											{
												for (int c = 0; c < COLS; c++)
												{
													copyType[r][c] = pieceType[r][c];
													copyRot[r][c] = pieceRot[r][c];
												}
											}
											// ---------- TEST ROTATION ----------
											if (pass == 1)
											{
												copyRot[i][j] = (copyRot[i][j] + 1) % 4;
											}
											// ---------- TEST SWAP ----------
											else if (pass == 2)
											{
												int temp = copyType[i][j];
												copyType[i][j] = copyType[nr][nc];
												copyType[nr][nc] = temp;
												temp = copyRot[i][j];
												copyRot[i][j] = copyRot[nr][nc];
												copyRot[nr][nc] = temp;
											}
											// ---------- CHECK POWER ----------
											// DUPLICATE 3 of 3: Network search (D2, D5 and D7).
											bool power[ROWS][COLS] = {};
											int test_batteries = 0;
											int test_powered_tiles = 0;
											if (source_x != -1 && source_y != -1)
											{
												int queuer[CELLS], queuec[CELLS];
												int head = 0, tail = 0;
												queuer[tail] = source_x;
												queuec[tail] = source_y;
												power[source_x][source_y] = true;
												tail++;
												while (head < tail)
												{
													int r = queuer[head];
													int c = queuec[head];
													head++;
													int curr_piece = copyType[r][c];
													int curr_rot = copyRot[r][c];
													for (int d = 0; d < DIRS; d++)
													{
														int next_row = r + ROW_STEP[d];
														int next_col = c + COL_STEP[d];
														if (next_row < 0 || next_row >= ROWS || next_col < 0 || next_col >= COLS)
															continue;
														if (power[next_row][next_col])
															continue;
														int opposite_dir = (d + 2) % DIRS;
														int currentSide = (d - curr_rot + DIRS) % DIRS;
														int nextSide = (opposite_dir - copyRot[next_row][next_col] + DIRS) % DIRS;
														if (BASE_OPEN[curr_piece][currentSide] && BASE_OPEN[copyType[next_row][next_col]][nextSide])
														{
															power[next_row][next_col] = true;
															queuer[tail] = next_row;
															queuec[tail] = next_col;
															tail++;
														}
													}
												}
												for (int r = 0; r < ROWS; r++)
												{
													for (int c = 0; c < COLS; c++)
													{
														if (copyType[r][c] == BATTERY && power[r][c])
														{
															test_batteries++;
														}
													}
												}
												test_powered_tiles = tail - 1 - test_batteries;
											}
											int score = test_batteries * 1000 + test_powered_tiles * 10;
											// Save the original board's score
											if (pass == 0)
											{
												best_score = score;
												continue;
											}
											// ---------- BEST ROTATION ----------
											if (pass == 1 && best_score < score)
											{
												found_hint = true;
												is_swap_best = false;
												circuit = (test_batteries > 0);
												best_score = score;
												rbest_row = i;
												rbest_col = j;
												rbest_powered = test_powered_tiles;
											}
											// ---------- BEST SWAP ----------
											if (pass == 2 && best_score < score)
											{
												found_hint = true;
												is_swap_best = true;
												circuit = (test_batteries > 0);
												best_score = score;
												sbest_row = i;
												sbest_col = j;
												sbest_swap = dir;
												sbest_powered = test_powered_tiles;
											}
										}
									}
								}
							}
							// ---------- PREPARE HINT MESSAGE ----------
							if (!found_hint)
							{
								snprintf(message, LINE_SIZE, "Hint: No single move improves the circuit right now.");
							}
							else if (circuit)
							{
								if (is_swap_best)
								{
									snprintf(message, LINE_SIZE, "Hint: S %d %d %c completes the circuit!", sbest_row + 1, sbest_col + 1, DIR_LETTER[sbest_swap]);
								}
								else
								{
									snprintf(message, LINE_SIZE, "Hint: R %d %d completes the circuit!", rbest_row + 1, rbest_col + 1);
								}
							}
							else
							{
								if (is_swap_best)
								{
									snprintf(message, LINE_SIZE, "Hint: S %d %d %c grows the powered network to %d tiles.", sbest_row + 1, sbest_col + 1, DIR_LETTER[sbest_swap], sbest_powered);
								}
								else
								{
									snprintf(message, LINE_SIZE, "Hint: R %d %d grows the powered network to %d tiles.", rbest_row + 1, rbest_col + 1, rbest_powered);
								}
							}
							if (message[0] != '\0')
							{
								if (USE_COLOR)
								{
									cout << ANSI_CODE[COLOR_CYAN];
								}
								cout << endl << message << endl << endl;
								if (USE_COLOR)
								{
									cout << ANSI_CODE[COLOR_RESET];
								}
							}
						}
					}
					// ===== D6 - End-of-level win and loss checks =====
					if (score >= LEVEL_TARGET[level_choice])
					{
						int bonus = moves_left * BONUS_PER_MOVE;
						score += bonus;
						// ===== D7 - Insert the winning score into the top five =====
						int pos = 0;
						while (pos < high_count && high_scores[pos] >= score)
						{
							pos++;
						}
						// Insert only if the score belongs in the top 5
						if (pos < MAX_SCORES)
						{
							int last = high_count;
							if (last == MAX_SCORES)
							{
								last = MAX_SCORES - 1;
							}
							// Move lower scores one position down
							for (int i = last; i > pos; i--)
							{
								high_scores[i] = high_scores[i - 1];
								high_levels[i] = high_levels[i - 1];
								strcpy(high_names[i], high_names[i - 1]);
							}
							// Store the winning player's information
							high_scores[pos] = score;
							high_levels[pos] = level_choice + 1;
							strcpy(high_names[pos], name);
							if (high_count < MAX_SCORES)
							{
								high_count++;
							}
						}
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_GREEN];
						}
						cout << endl << "*** LEVEL COMPLETE! ***" << endl;
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_RESET];
						}
						cout << "Score " << score - bonus << " + bonus " << bonus << " (" << moves_left << " moves left x " << BONUS_PER_MOVE << ") = " << score << endl;
						cout << "Moves used: " << (LEVEL_MOVES[level_choice] - moves_left) << "   Best stage: " << best_stage << " points" << "   Cascades: " << cascade << endl;
					}
					else if (moves_left == 0)
					{
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_RED];
						}
						cout << endl << "*** OUT OF MOVES ***" << endl;
						if (USE_COLOR)
						{
							cout << ANSI_CODE[COLOR_RESET];
						}
						cout << "Final score: " << score << " / " << LEVEL_TARGET[level_choice] << endl;
						cout << "Moves used: " << LEVEL_MOVES[level_choice] << "   Best stage: " << best_stage << " points" << "   Cascades: " << cascade << endl;
					}
				}
				cout << endl;
				break;
			}
		}
		// ===== D3 - How to play =====
		case 2:
		{
			cout << endl << "HOW TO PLAY" << endl;
			cout << "  The board is an 8 x 8 grid of wire tiles. Energy leaves the source S and" << endl;
			cout << "  flows along wires. Two tiles connect only when both have an arm on the shared side." << endl;
			cout << "  Rotate or swap tiles to build a path from S to a battery B." << endl;
			cout << endl;
			cout << "  When a battery is powered you complete a CIRCUIT:" << endl;
			cout << "    - every powered wire tile is removed and replaced by a new random tile;" << endl;
			cout << "    - points = tiles x 10 x stage multiplier + 100 for each powered battery;" << endl;
			cout << "    - if the new tiles form another circuit, it is a CASCADE: the next stage" << endl;
			cout << "      scores again with a bigger multiplier (x2, then x3 at most), up to 10 stages." << endl;
			cout << endl;
			cout << "  Each rotate or swap uses one move. Hints and help are free." << endl;
			cout << "  Reach the target score before your moves run out to win the level." << endl;
			cout << "  Moves you have left give a bonus of 10 points each." << endl;
			cout << endl;
			cout << "COMMANDS (capital or small letters both work)" << endl;
			cout << "  R row col          Rotate a tile a quarter turn clockwise.   Example: R 4 2" << endl;
			cout << "  S row col dir      Swap a tile with its neighbour U, D, L or R. Example: S 4 2 R" << endl;
			cout << "  H                  Hint: suggests a good move (limited, does not use a move)" << endl;
			cout << "  HELP               Show this list" << endl;
			cout << "  Q                  Quit the level (asks to confirm)" << endl;
			cout << endl;
			cout << "SYMBOLS" << endl;
			cout << "  S = source (energy starts here)     B = battery (connect it to score)" << endl;
			cout << "  | and - = straight wire   + = corner, T-junction or cross   * = powered wire" << endl;
			cout << "  Yellow = powered.  White = connected, no power.  Red arm = powered but leads nowhere." << endl;
			cout << "  Green = current is flowing through the SOURCE to the BATTERY and the circuit is connected." << endl;
			cout << "  Two tiles connect only when BOTH have an arm on the side they share." << endl;
			cout << endl;
			break;
		}
		// ===== D7 - Display high scores =====
		case 3:
		{
			cout << endl << "HIGH SCORES" << endl;
			if (high_count == 0)
			{
				cout << "No levels completed yet." << endl;
			}
			else
			{
				cout << right << setw(6) << "Rank" << "  " << left << setw(NAME_SIZE + 2) << "Name" << right << setw(8) << "Score" << setw(8) << "Level" << endl;
				for (int i = 0; i < high_count; i++)
				{
					cout << right << setw(6) << i + 1 << "  " << left << setw(NAME_SIZE + 2) << high_names[i] << right << setw(8) << high_scores[i] << setw(8) << high_levels[i] << endl;
				}
			}
			cout << endl;
			break;
		}
		// ===== D1 - Exit the main menu =====
		case 0:
			cout << "Goodbye." << endl;
			is_running = false;
			break;
		}
	}
	return 0;
}
