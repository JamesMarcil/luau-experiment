--!strict
-- ============================================================================
-- Tic-Tac-Toe Game with Interactive Player Input & Minimax AI
-- ============================================================================

-- Cast _G.readline injected by C++ host
local readline: (prompt: string?) -> string? = (_G :: any).readline

type Player = "X" | "O"
type Cell = Player | " "
type Board = { Cell }

local BoardUtil = {}

function BoardUtil.new(): Board
    local board: Board = {}
    for i = 1, 9 do
        board[i] = " "
    end
    return board
end

function BoardUtil.display(board: Board)
    print("\n   1   2   3")
    print(string.format("1  %s | %s | %s", board[1], board[2], board[3]))
    print("  ---+---+---")
    print(string.format("2  %s | %s | %s", board[4], board[5], board[6]))
    print("  ---+---+---")
    print(string.format("3  %s | %s | %s\n", board[7], board[8], board[9]))
end

local WINNING_COMBOS = {
    { 1, 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 }, -- Rows
    { 1, 4, 7 }, { 2, 5, 8 }, { 3, 6, 9 }, -- Columns
    { 1, 5, 9 }, { 3, 5, 7 }               -- Diagonals
}

function BoardUtil.checkWinner(board: Board): Player?
    for _, combo in WINNING_COMBOS do
        local a, b, c = combo[1], combo[2], combo[3]
        if board[a] ~= " " and board[a] == board[b] and board[b] == board[c] then
            return board[a] :: Player
        end
    end
    return nil
end

function BoardUtil.isFull(board: Board): boolean
    for i = 1, 9 do
        if board[i] == " " then
            return false
        end
    end
    return true
end

function BoardUtil.getAvailableMoves(board: Board): { number }
    local moves: { number } = {}
    for i = 1, 9 do
        if board[i] == " " then
            table.insert(moves, i)
        end
    end
    return moves
end

-- ============================================================================
-- AI Player (Minimax algorithm with optimal move selection)
-- ============================================================================

local AI = {}

function AI.minimax(board: Board, depth: number, isMaximizing: boolean, aiPlayer: Player, humanPlayer: Player): number
    local winner = BoardUtil.checkWinner(board)
    if winner == aiPlayer then
        return 10 - depth
    elseif winner == humanPlayer then
        return depth - 10
    elseif BoardUtil.isFull(board) then
        return 0
    end

    if isMaximizing then
        local maxEval = -100
        for _, move in BoardUtil.getAvailableMoves(board) do
            board[move] = aiPlayer
            local score = AI.minimax(board, depth + 1, false, aiPlayer, humanPlayer)
            board[move] = " "
            maxEval = math.max(maxEval, score)
        end
        return maxEval
    else
        local minEval = 100
        for _, move in BoardUtil.getAvailableMoves(board) do
            board[move] = humanPlayer
            local score = AI.minimax(board, depth + 1, true, aiPlayer, humanPlayer)
            board[move] = " "
            minEval = math.min(minEval, score)
        end
        return minEval
    end
end

function AI.getBestMove(board: Board, aiPlayer: Player): number
    local humanPlayer: Player = if aiPlayer == "X" then "O" else "X"
    local bestScore = -100
    local bestMove = 1

    for _, move in BoardUtil.getAvailableMoves(board) do
        board[move] = aiPlayer
        local score = AI.minimax(board, 0, false, aiPlayer, humanPlayer)
        board[move] = " "
        if score > bestScore then
            bestScore = score
            bestMove = move
        end
    end

    return bestMove
end

-- Prompt Player 1 for cell move (1-9) via standard input
local function getHumanMove(board: Board): number
    while true do
        local input = if readline then readline("Player 'X', choose your move (1-9): ") else nil
        if not input then
            print("No input stream available (EOF). Exiting game.")
            return 0
        end

        -- Trim whitespace and carriage returns
        local trimmed = string.match(input, "^%s*(.-)%s*$")
        if trimmed and trimmed ~= "" then
            local move = tonumber(trimmed)
            if not move or move < 1 or move > 9 or math.floor(move) ~= move then
                print("Invalid input! Please enter a whole number between 1 and 9.")
            elseif board[move] ~= " " then
                print(string.format("Cell %d is already occupied! Choose an empty cell.", move))
            else
                return move
            end
        end
    end
end

-- ============================================================================
-- Interactive Game Loop
-- ============================================================================

local function playGame()
    print("==================================================")
    print("  Interactive Tic-Tac-Toe: Player ('X') vs AI ('O')")
    print("  Board cells are indexed 1 (top-left) to 9 (bottom-right)")
    print("==================================================")

    local board = BoardUtil.new()
    local currentPlayer: Player = "X"

    BoardUtil.display(board)

    while true do
        local winner = BoardUtil.checkWinner(board)
        if winner then
            if winner == "X" then
                print("🎉 Congratulations! Player 'X' wins!")
            else
                print("🤖 AI ('O') wins the game!")
            end
            break
        end

        if BoardUtil.isFull(board) then
            print("🤝 Game ended in a Draw!")
            break
        end

        if currentPlayer == "X" then
            local move = getHumanMove(board)
            if move == 0 then
                break
            end
            board[move] = "X"
            print(string.format("\n-> Player 'X' placed on cell %d", move))
        else
            local aiMove = AI.getBestMove(board, "O")
            board[aiMove] = "O"
            print(string.format("\n-> AI ('O') placed on cell %d", aiMove))
        end

        BoardUtil.display(board)
        currentPlayer = if currentPlayer == "X" then "O" else "X"
    end
end

playGame()
return 0