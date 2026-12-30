#include <raylib.h>
#include <vector>
#include <utility>
#include <cstddef>

// ------------------------------------------------------------
// Each algorithm runs once on a copy of the data and records
// what it did as a list of operations. The visualizer then
// replays those operations at an adjustable speed.
// ------------------------------------------------------------
enum OpType { OP_COMPARE = 0, OP_SWAP = 1, OP_WRITE = 2 };

struct Op
{
    int type;
    int a;   // index
    int b;   // second index (compare/swap) or value (write)
};

static const int N = 100;
static const char* ALGO_NAMES[] = {
    "Bubble Sort", "Selection Sort", "Insertion Sort",
    "Quick Sort", "Merge Sort", "Heap Sort"
};
static const int ALGO_COUNT = 6;

// ---------------- Algorithm recorders ----------------

static void RecBubble(std::vector<int> w, std::vector<Op>& ops)
{
    int n = (int)w.size();
    for (int i = 0; i < n - 1; i++)
    {
        for (int j = 0; j < n - 1 - i; j++)     
        {
            ops.push_back({ OP_COMPARE, j, j + 1 });
            if (w[j] > w[j + 1])
            {
                std::swap(w[j], w[j + 1]);
                ops.push_back({ OP_SWAP, j, j + 1 });
            }
        }
    }
}

static void RecSelection(std::vector<int> w, std::vector<Op>& ops)
{
    int n = (int)w.size();
    for (int i = 0; i < n - 1; i++)
    {
        int mn = i;
        for (int j = i + 1; j < n; j++)
        {
            ops.push_back({ OP_COMPARE, mn, j });
            if (w[j] < w[mn]) mn = j;
        }
        if (mn != i)
        {
            std::swap(w[i], w[mn]);
            ops.push_back({ OP_SWAP, i, mn });
        }
    }
}

static void RecInsertion(std::vector<int> w, std::vector<Op>& ops)
{
    int n = (int)w.size();
    for (int i = 1; i < n; i++)
    {
        int j = i;
        while (j > 0)
        {
            ops.push_back({ OP_COMPARE, j - 1, j });
            if (w[j - 1] > w[j])
            {
                std::swap(w[j - 1], w[j]);
                ops.push_back({ OP_SWAP, j - 1, j });
                j--;
            }
            else break;
        }
    }
}

static void QuickRec(std::vector<int>& w, std::vector<Op>& ops, int lo, int hi)
{
    if (lo >= hi) return;
    int pivot = w[hi];
    int i = lo;
    for (int j = lo; j < hi; j++)
    {
        ops.push_back({ OP_COMPARE, j, hi });
        if (w[j] < pivot)
        {
            if (i != j)
            {
                std::swap(w[i], w[j]);
                ops.push_back({ OP_SWAP, i, j });
            }
            i++;
        }
    }
    if (i != hi)
    {
        std::swap(w[i], w[hi]);
        ops.push_back({ OP_SWAP, i, hi });
    }
    QuickRec(w, ops, lo, i - 1);
    QuickRec(w, ops, i + 1, hi);
}

static void RecQuick(std::vector<int> w, std::vector<Op>& ops)
{
    QuickRec(w, ops, 0, (int)w.size() - 1);
}

static void MergeRec(std::vector<int>& w, std::vector<Op>& ops, int l, int r)
{
    if (l >= r) return;
    int m = (l + r) / 2;
    MergeRec(w, ops, l, m);
    MergeRec(w, ops, m + 1, r);

    std::vector<int> tmp(w.begin() + l, w.begin() + r + 1);
    int i = l, j = m + 1, k = l;

    while (i <= m && j <= r)
    {
        ops.push_back({ OP_COMPARE, i, j });
        if (tmp[i - l] <= tmp[j - l]) { w[k] = tmp[i - l]; i++; }
        else                          { w[k] = tmp[j - l]; j++; }
        ops.push_back({ OP_WRITE, k, w[k] });
        k++;
    }
    while (i <= m) { w[k] = tmp[i - l]; i++; ops.push_back({ OP_WRITE, k, w[k] }); k++; }
    while (j <= r) { w[k] = tmp[j - l]; j++; ops.push_back({ OP_WRITE, k, w[k] }); k++; }
}

static void RecMerge(std::vector<int> w, std::vector<Op>& ops)
{
    MergeRec(w, ops, 0, (int)w.size() - 1);
}

static void SiftDown(std::vector<int>& w, std::vector<Op>& ops, int n, int i)
{
    while (true)
    {
        int largest = i;
        int l = 2 * i + 1;
        int r = 2 * i + 2;

        if (l < n)
        {
            ops.push_back({ OP_COMPARE, l, largest });
            if (w[l] > w[largest]) largest = l;
        }
        if (r < n)
        {
            ops.push_back({ OP_COMPARE, r, largest });
            if (w[r] > w[largest]) largest = r;
        }
        if (largest == i) break;

        std::swap(w[i], w[largest]);
        ops.push_back({ OP_SWAP, i, largest });
        i = largest;
    }
}

static void RecHeap(std::vector<int> w, std::vector<Op>& ops)
{
    int n = (int)w.size();
    for (int i = n / 2 - 1; i >= 0; i--) SiftDown(w, ops, n, i);
    for (int end = n - 1; end > 0; end--)
    {
        std::swap(w[0], w[end]);
        ops.push_back({ OP_SWAP, 0, end });
        SiftDown(w, ops, end, 0);
    }
}

static void GenerateOps(int algo, const std::vector<int>& data, std::vector<Op>& ops)
{
    ops.clear();
    switch (algo)
    {
        case 0: RecBubble(data, ops);    break;
        case 1: RecSelection(data, ops); break;
        case 2: RecInsertion(data, ops); break;
        case 3: RecQuick(data, ops);     break;
        case 4: RecMerge(data, ops);     break;
        case 5: RecHeap(data, ops);      break;
    }
}

// ---------------- Helpers ----------------

static void Shuffle(std::vector<int>& v)
{
    for (int i = (int)v.size() - 1; i > 0; i--)
    {
        int j = GetRandomValue(0, i);
        std::swap(v[i], v[j]);
    }
}

enum State { IDLE, RUNNING, PAUSED, SWEEP, DONE };

int main()
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1100, 700, "Sorting Visualizer - 100 bars");
    SetTargetFPS(60);

    // Operations per second for each speed level
    const float SPEEDS[] = { 20, 60, 200, 600, 2000, 6000, 20000 };
    const int SPEED_COUNT = 7;
    int speedIdx = 3;

    std::vector<int> original(N);
    for (int i = 0; i < N; i++) original[i] = i + 1;
    Shuffle(original);

    std::vector<int> bars = original;
    std::vector<Op> ops;
    size_t opIdx = 0;
    float acc = 0.0f;

    int algo = 0;
    State state = IDLE;
    long comparisons = 0;
    long swapsWrites = 0;
    int hiA = -1, hiB = -1, hiType = OP_COMPARE;
    int sweep = 0;

    auto resetRun = [&]()
    {
        bars = original;
        ops.clear();
        opIdx = 0;
        acc = 0.0f;
        comparisons = 0;
        swapsWrites = 0;
        hiA = hiB = -1;
        sweep = 0;
        state = IDLE;
    };

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();

        // ---------- Input ----------
        for (int a = 0; a < ALGO_COUNT; a++)
        {
            if (IsKeyPressed(KEY_ONE + a))
            {
                algo = a;
                resetRun();
            }
        }

        if (IsKeyPressed(KEY_R))
        {
            Shuffle(original);
            resetRun();
        }

        if (IsKeyPressed(KEY_BACKSPACE)) resetRun();   // same data, start over

        if (IsKeyPressed(KEY_UP)   && speedIdx < SPEED_COUNT - 1) speedIdx++;
        if (IsKeyPressed(KEY_DOWN) && speedIdx > 0)               speedIdx--;

        if (IsKeyPressed(KEY_SPACE))
        {
            if (state == IDLE)
            {
                GenerateOps(algo, bars, ops);
                opIdx = 0;
                state = RUNNING;
            }
            else if (state == RUNNING) state = PAUSED;
            else if (state == PAUSED)  state = RUNNING;
        }

        // ---------- Update ----------
        if (state == RUNNING)
        {
            acc += SPEEDS[speedIdx] * dt;
            while (acc >= 1.0f && opIdx < ops.size())
            {
                acc -= 1.0f;
                const Op& op = ops[opIdx++];

                if (op.type == OP_COMPARE)
                {
                    comparisons++;
                }
                else if (op.type == OP_SWAP)
                {
                    std::swap(bars[op.a], bars[op.b]);
                    swapsWrites++;
                }
                else
                {
                    bars[op.a] = op.b;
                    swapsWrites++;
                }
                hiA = op.a;
                hiB = (op.type == OP_WRITE) ? -1 : op.b;
                hiType = op.type;
            }

            if (opIdx >= ops.size())
            {
                state = SWEEP;
                sweep = 0;
                hiA = hiB = -1;
            }
        }
        else if (state == SWEEP)
        {
            sweep += 2;
            if (sweep >= N) { sweep = N; state = DONE; }
        }

        // ---------- Draw ----------
        BeginDrawing();
        DrawRectangleGradientV(0, 0, sw, sh, { 18, 18, 32, 255 }, { 38, 24, 54, 255 });

        const int topArea = 130;
        float areaH = (float)(sh - topArea - 20);
        float barW = (float)(sw - 40) / N;

        for (int i = 0; i < N; i++)
        {
            float bh = areaH * bars[i] / N;
            float x = 20.0f + i * barW;
            float y = (float)sh - 10.0f - bh;

            Color c = ColorFromHSV(bars[i] * 2.6f, 0.65f, 0.85f);

            if (state == SWEEP || state == DONE)
            {
                if (i < sweep) c = { 80, 230, 120, 255 };
            }
            else if (i == hiA || i == hiB)
            {
                c = (hiType == OP_COMPARE) ? WHITE : RED;
            }

            DrawRectangleRec({ x, y, barW - 1.0f, bh }, c);
        }

        // HUD
        DrawRectangle(10, 10, sw - 20, 108, Fade(BLACK, 0.45f));
        DrawText(TextFormat("%s", ALGO_NAMES[algo]), 24, 18, 30, YELLOW);

        const char* stateText = "Ready - press SPACE";
        if (state == RUNNING) stateText = "Sorting...";
        else if (state == PAUSED) stateText = "Paused";
        else if (state == SWEEP || state == DONE) stateText = "Sorted!";
        DrawText(stateText, 24, 54, 20, RAYWHITE);

        DrawText(TextFormat("Comparisons: %ld", comparisons), 24, 82, 18, SKYBLUE);
        DrawText(TextFormat("Swaps/Writes: %ld", swapsWrites), 230, 82, 18, ORANGE);
        DrawText(TextFormat("Speed: %d/%d (%.0f ops/s)", speedIdx + 1, SPEED_COUNT,
                            SPEEDS[speedIdx]), 440, 82, 18, RAYWHITE);

        DrawText("1-6: algorithm   SPACE: start/pause", 440, 20, 18, LIGHTGRAY);
        DrawText("UP/DOWN: speed   R: shuffle   BACKSPACE: restart", 440, 44, 18, LIGHTGRAY);

        DrawFPS(sw - 100, 20);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}

