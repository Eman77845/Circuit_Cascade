#include <iostream>
#include<cstdlib>
#include <limits>
#include<ctime>
#include<iomanip>
#include<cstring>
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
const int dev_test = 0;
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
int main()
{
	cout << setw(70) << setfill('=') << " " << endl;
	cout << setfill(' ');
	cout << setw(15) << "C I R C U T" << setw(15) << "C A S C A D E" << endl;
	cout << setw(35) << "connect the source to bettries." << setw(20) << "Trigger cascades." << endl;
	cout << setw(70) << setfill('=') << " " << endl;
	cout << setfill(' ');
    char name[LINE_SIZE];
    bool validName = false;
    do
    {
        cout << "Enter your name: ";
        if (!cin.getline(name, LINE_SIZE))
        {
            if (cin.eof())
            {
				cout << endl << "Input ended. Goodbye." << endl;
                return 0;
            }
            // Input line was too long for the array
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << "Invalid name. Please try again." << endl;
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
                bool isLetter =(ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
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
            cout << "Invalid name. Use 1 to 20 letters, digits or spaces, "
                << "with at least one letter."<<endl;
        }
    } while (!validName);
    cout << "Welcome, " << name << "!" << endl << endl;
    bool is_running = true;
    while (is_running)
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
        do
        {
            cout << "Choice: ";
            char choice[LINE_SIZE];
            if (!cin.getline(choice, LINE_SIZE))
            {
                if (cin.eof())
                {
                    cout << endl << "Input ended. Goodbye." << endl;
                    return 0;
                }
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Please type a number." << endl;
                continue;
            }
            // Trim whitespace from beginning and end of choice
            int start = 0;
            while (choice[start] == ' ' || choice[start] == '\t' ||
                choice[start] == '\r')
            {
                start++;
            }
            int end = start;
            while (choice[end] != '\0')
            {
                end++;
            }

            while (end > start &&
                (choice[end - 1] == ' ' || choice[end - 1] == '\t' ||
                    choice[end - 1] == '\r'))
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
                if (choice[i] < '0' || choice[i] > '9')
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
        case 1:
        {
            cout << endl << "CHOOSE A LEVEL " << endl;
            for (int i = 0; i < LEVELS;i++)
                cout << "  " << i + 1 << "  " << LEVEL_NAME[i] << "  moves " << LEVEL_MOVES[i] << "  target " << LEVEL_TARGET[i]
                << "  hints " << LEVEL_HINTS[i] << endl;
            cout << "  0 Back " << endl;
            bool level_is_range = false;
            int level_choice = 0;
            do
            {
                char level_input[LINE_SIZE];
                cout << "Choice: ";
                if (!cin.getline(level_input, LINE_SIZE))
                {
                    if (cin.eof())
                    {
                        cout << endl << "Input ended. Goodbye." << endl;
                        return 0;
                    }
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Please type a number from 0 to 3." << endl;
                    continue;
                }
                // Trim spaces from the beginning.
                int start = 0;
                while (level_input[start] == ' ')
                {
                    start++;
                }
                // Find the end of the input.
                int end = start;
                while (level_input[end] != '\0')
                {
                    end++;
                }
                // Trim spaces from the end
                while (end > start && level_input[end - 1] == ' ')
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
                for (int i = 0; i < len; i++)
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
                    cout << "Please choose 0, 1, 2 or 3." << endl;
                }
                else
                {
                    level_is_range = true;
                }

            } while (!level_is_range);

            if (level_choice == 0)
            {
                cout << "Returning to the main menu." << endl;
            }
            else
            {
                int used_moves=0, score_win=0, hints_used=0;
                int selected_level = level_choice - 1;
                cout << setw(70) << setfill('=') << " " << endl;
                cout << setfill(' ');
                cout << " LEVEL " << selected_level + 1 << " : " << LEVEL_NAME[selected_level] << "         Player : " << name << endl;
                cout << " Moves left: " << LEVEL_MOVES[selected_level] - used_moves << "/" << LEVEL_MOVES[selected_level] << "     Score: " 
                    << LEVEL_TARGET[selected_level] - score_win << "/" <<
                    LEVEL_TARGET[selected_level] << "   Hints: " << LEVEL_HINTS[selected_level] - hints_used << endl;
                cout << setw(70) << setfill('=') << " " << endl;
                cout << setfill(' ');
            }
            break;
        }
        case 2:
            cout << endl;
            cout << "================ CIRCUIT CASCADE: HOW TO PLAY ================" << endl;
            cout << endl;
            cout << "GOAL" << endl;
            cout << "Connect the source S to a battery B by rotating or swapping tiles." << endl;
            cout << "Reach the level's target score before you run out of moves." << endl;
            cout << "\n";
            cout << "TILES AND CONNECTIONS" << endl;
            cout << "I = straight wire     L = corner     T = T-junction     X = cross" << endl;
            cout << "S = source (energy starts here)       B = battery" << endl;
            cout << "Rotate a wire to change which sides are open. X cannot be rotated." << endl;
            cout << "Two neighboring tiles connect only when BOTH open toward each other." << endl;
            cout << endl;
            cout << "COMMANDS (capital or small letters both work)" << endl;
            cout << "  R row col       Rotate one tile clockwise. Example: R 4 2" << endl;
            cout << "  S row col dir   Swap with a neighbor U, D, L or R. Example: S 4 2 R" << endl;
            cout << "  H               Ask for a hint (limited; does not use a move)" << endl;
            cout << "  HELP            Show the command and symbol list" << endl;
            cout << "  Q               Quit the level (asks you to confirm)" << endl;
            cout << endl;
            cout << "SCORING AND LEVELS" << endl;
            cout << "A powered battery completes a circuit. Powered wires are removed," << endl;
            cout << "replaced with random tiles, and checked again for a cascade." << endl;
            cout << "Stage points = powered wires x 10 x stage multiplier" << endl;
            cout << "               + 100 points for each powered battery." << endl;
            cout << "Multipliers are x1, x2, then x3 (maximum). Reach the target to win." << endl;
            cout << "A win adds 10 points for each move left. Running out of moves loses." << endl;
            cout << endl;
            cout << "==============================================================" << endl << endl;
            break;
        case 3:
            cout << "High scores" << endl;
            // Display the high-score table here.
            break;
        case 0:
            cout << "Goodbye." << endl;
            is_running = false;
            break;
        }
    }
	return 0;
}