#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_COINS 50
#define MAX_TARGET 10000
#define MAX_DP 10001

typedef struct {
    int coins[MAX_COINS];
    int count;
    int target;
} Input;

typedef struct {
    long long ways;
    double time_ms;
    int method;
} Result;

typedef struct {
    long long dp[MAX_DP];
    int target;
    int coins[MAX_COINS];
    int coin_count;
} DPTable;

void print_banner(void) {
    printf("\n");
    printf("========================================\n");
    printf("  COIN CHANGE WAYS COUNTER  \n");
    printf("  Count all combination that sum to a target\n");
    printf("========================================\n");
    printf("\n");
}

void print_separator(void) {
    printf("----------------------------------------\n");
}

void print_menu(void) {
    printf("\n========================================\n");
    printf("  MENU\n");
    printf("----------------------------------------\n");
    printf("  1. Count ways (Bottom-Up DP)\n");
    printf("  2. Count ways (Top-Down Memoization)\n");
    printf("  3. Comparison Mode (Both Algorithms)\n");
    printf("  4. Show DP Table\n");
    printf("  5. Help / Edge Case Info\n");
    printf("  0. Exit\n");
    printf("========================================\n");
    printf("\nChoice: ");
}

int compare_ints(const void *a, const void *b) {
    return (*(int *)a - *(int *)b);
}

int remove_duplicates(int *arr, int n) {
    if (n == 0) return 0;
    qsort(arr, n, sizeof(int), compare_ints);
    int unique = 1;
    for (int i = 1; i < n; i++) {
        if (arr[i] != arr[unique - 1]) {
            arr[unique++] = arr[i];
        }
    }
    return unique;
}

int remove_invalid(int *arr, int n) {
    int valid = 0;
    for (int i = 0; i < n; i++) {
        if (arr[i] > 0) {
            arr[valid++] = arr[i];
        }
    }
    return valid;
}

int validate_input(Input *inp) {
    if (inp->count == 0) {
        printf("ERROR: No valid coins provided.\n");
        return 0;
    }
    if (inp->target < 0) {
        printf("ERROR: Target must be non-negative.\n");
        return 0;
    }
    if (inp->target > MAX_TARGET) {
        printf("ERROR: Target too large (max %d).\n", MAX_TARGET);
        return 0;
    }
    return 1;
}

int read_coins(Input *inp) {
    char line[512];
    printf("Enter coin denominations (space-separated, e.g. 1 2 5): ");
    if (fgets(line, sizeof(line), stdin) == NULL) return 0;

    inp->count = 0;
    char *token = strtok(line, " ,\t\n");
    while (token != NULL && inp->count < MAX_COINS) {
        int val = atoi(token);
        inp->coins[inp->count++] = val;
        token = strtok(NULL, " ,\t\n");
    }

    inp->count = remove_invalid(inp->coins, inp->count);
    int before = inp->count;
    inp->count = remove_duplicates(inp->coins, inp->count);
    if (inp->count < before) {
        printf("INFO: Duplicate coins removed. Using: ");
        for (int i = 0; i < inp->count; i++) printf("%d ", inp->coins[i]);
        printf("\n");
    }

    return inp->count > 0;
}

int read_target(Input *inp) {
    printf("Enter target sum: ");
    if (scanf("%d", &inp->target) != 1) {
        printf("ERROR: Invalid target input.\n");
        return 0;
    }
    while (getchar() != '\n');
    return 1;
}

long long bottom_up_dp(int *coins, int n, int target, long long *dp_out) {
    long long *dp = (long long *)calloc(target + 1, sizeof(long long));
    if (!dp) { printf("ERROR: Memory allocation failed.\n"); return -1; }

    dp[0] = 1;
    for (int i = 0; i < n; i++) {
        for (int j = coins[i]; j <= target; j++) {
            dp[j] += dp[j - coins[i]];
        }
    }

    long long result = dp[target];
    if (dp_out) {
        for (int i = 0; i <= target; i++) dp_out[i] = dp[i];
    }
    free(dp);
    return result;
}

long long memo[MAX_DP][MAX_COINS];
int memo_set[MAX_DP][MAX_COINS];

long long top_down_helper(int *coins, int n, int remaining, int idx) {
    if (remaining == 0) return 1;
    if (remaining < 0 || idx >= n) return 0;
    if (memo_set[remaining][idx]) return memo[remaining][idx];

    long long use = top_down_helper(coins, n, remaining - coins[idx], idx);
    long long skip = top_down_helper(coins, n, remaining, idx + 1);

    memo[remaining][idx] = use + skip;
    memo_set[remaining][idx] = 1;
    return memo[remaining][idx];
}

long long top_down_dp(int *coins, int n, int target) {
    if (target >= MAX_DP || n > MAX_COINS) {
        printf("ERROR: Input exceeds memo table size.\n");
        return -1;
    }
    memset(memo_set, 0, sizeof(memo_set));
    return top_down_helper(coins, n, target, 0);
}

double get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1.0e6;
}

Result run_bottom_up(Input *inp, long long *dp_table) {
    Result r;
    r.method = 1;
    double t1 = get_time_ms();
    r.ways = bottom_up_dp(inp->coins, inp->count, inp->target, dp_table);
    double t2 = get_time_ms();
    r.time_ms = t2 - t1;
    return r;
}

Result run_top_down(Input *inp) {
    Result r;
    r.method = 2;
    double t1 = get_time_ms();
    r.ways = top_down_dp(inp->coins, inp->count, inp->target);
    double t2 = get_time_ms();
    r.time_ms = t2 - t1;
    return r;
}

void explain_result(long long ways, int target, int *coins, int n) {
    printf("\n========================================\n");
    printf("  RESULT\n");
    printf("----------------------------------------\n");
    printf("  Ways to make %d using coins {", target);
    for (int i = 0; i < n; i++) {
        printf("%d", coins[i]);
        if (i < n - 1) printf(", ");
    }
    printf("}: ");
    if (ways == 0) {
        printf("0\n");
        printf("  EXPLAIN: It is IMPOSSIBLE to form %d with these coins.\n", target);
    } else {
        printf("%lld\n", ways);
        printf("  EXPLAIN: There %s exactly %lld unique combination%s.\n",
               ways == 1 ? "is" : "are", ways, ways == 1 ? "" : "s");
    }
    printf("========================================\n");
}

void print_dp_table(long long *dp, int target, int *coins, int n) {
    printf("\n========================================\n");
    printf("  DP TABLE  dp[i] = ways to make sum i\n");
    printf("----------------------------------------\n");
    printf("  Sum  | Ways\n");
    printf("----------------------------------------\n");
    for (int i = 0; i <= target && i <= 50; i++) {
        printf("  %3d  | %lld\n", i, dp[i]);
    }
    if (target > 50) {
        printf("  ...  | ...\n");
        printf("  %3d  | %lld\n", target, dp[target]);
    }
    printf("----------------------------------------\n");
    printf("  NOTE: dp[i] = sum of dp[i - coin] for each coin.\n");
    printf("========================================\n");
    (void)n; (void)coins;
}

void print_comparison(Result bu, Result td) {
    printf("\n========================================\n");
    printf("  COMPARISON MODE\n");
    printf("----------------------------------------\n");
    printf("  %-28s %-18s %-18s\n", "Metric", "Bottom-Up DP", "Top-Down Memo");
    printf("----------------------------------------\n");
    printf("  %-28s %-18lld %-18lld\n", "Ways found", bu.ways, td.ways);
    printf("  %-28s %-18.4f %-18.4f\n", "Time (ms)", bu.time_ms, td.time_ms);
    printf("  %-28s %-18s %-18s\n", "Space", "O(target)", "O(target*coins)");
    printf("  %-28s %-18s %-18s\n", "Approach", "Iterative", "Recursive");
    printf("  %-28s %-18s %-18s\n", "Stack overflow risk", "None", "High targets");
    printf("----------------------------------------\n");
    if (bu.time_ms < td.time_ms) {
        printf("  WINNER: Bottom-Up DP is faster by %.4f ms\n", td.time_ms - bu.time_ms);
    } else if (td.time_ms < bu.time_ms) {
        printf("  WINNER: Top-Down Memoization is faster by %.4f ms\n", bu.time_ms - td.time_ms);
    } else {
        printf("  TIE: Both algorithms performed equally.\n");
    }
    printf("----------------------------------------\n");
    printf("  RECOMMENDATION: Bottom-Up DP is generally preferred:\n");
    printf("    - No recursion stack risk\n");
    printf("    - Better cache locality\n");
    printf("    - Simpler to trace\n");
    printf("========================================\n");
}

void print_help(void) {
    printf("\n========================================\n");
    printf("  HELP & EDGE CASES\n");
    printf("----------------------------------------\n");
    printf("  ALGORITHM GOAL:\n");
    printf("    Count how many ways coins can sum to a target.\n");
    printf("    Order does NOT matter (combinations, not permutations).\n\n");
    printf("  EDGE CASES HANDLED:\n");
    printf("    - Empty coin list          -> Error: no valid coins\n");
    printf("    - Negative/zero coins      -> Filtered out automatically\n");
    printf("    - Duplicate coins          -> Removed automatically\n");
    printf("    - Target = 0               -> Always 1 way (empty set)\n");
    printf("    - Target unreachable       -> Returns 0\n");
    printf("    - Target > %d             -> Rejected\n", MAX_TARGET);
    printf("    - Non-integer input        -> Treated as 0, filtered\n\n");
    printf("  EXAMPLES:\n");
    printf("    Coins: 1 2 5, Target: 5  -> 4 ways\n");
    printf("    Coins: 2,    Target: 3  -> 0 ways (impossible)\n");
    printf("    Coins: 1,    Target: 4  -> 1 way\n");
    printf("========================================\n");
}

void handle_single(Input *inp, int method) {
    if (!validate_input(inp)) return;

    if (inp->target == 0) {
        printf("\n========================================\n");
        printf("  RESULT: Target is 0.\n");
        printf("  There is exactly 1 way: use no coins.\n");
        printf("========================================\n");
        return;
    }

    Result r;
    long long dp_table[MAX_DP] = {0};

    if (method == 1) {
        r = run_bottom_up(inp, dp_table);
        printf("\n  Algorithm: Bottom-Up DP");
    } else {
        r = run_top_down(inp);
        printf("\n  Algorithm: Top-Down Memoization");
    }

    explain_result(r.ways, inp->target, inp->coins, inp->count);
    printf("  TIME: %.4f ms\n", r.time_ms);
}

void handle_dp_table(Input *inp) {
    if (!validate_input(inp)) return;
    long long dp_table[MAX_DP] = {0};
    bottom_up_dp(inp->coins, inp->count, inp->target, dp_table);
    print_dp_table(dp_table, inp->target, inp->coins, inp->count);
}

void handle_comparison(Input *inp) {
    if (!validate_input(inp)) return;

    if (inp->target >= MAX_DP || inp->count > MAX_COINS) {
        printf("ERROR: Input too large for top-down comparison.\n");
        return;
    }

    Result bu = run_bottom_up(inp, NULL);
    Result td = run_top_down(inp);
    print_comparison(bu, td);
}

int main(void) {
    print_banner();

    Input inp;
    int choice;
    int has_input = 0;

    while (1) {
        print_menu();
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            printf("ERROR: Invalid choice.\n");
            continue;
        }
        while (getchar() != '\n');

        if (choice == 0) {
            printf("\nGoodbye.\n\n");
            break;
        }

        if (choice == 5) {
            print_help();
            continue;
        }

        if (choice >= 1 && choice <= 4) {
            if (!has_input || choice != 4) {
                if (!read_coins(&inp)) {
                    printf("ERROR: Failed to read coins.\n");
                    continue;
                }
                if (!read_target(&inp)) {
                    continue;
                }
                has_input = 1;
            }

            switch (choice) {
                case 1: handle_single(&inp, 1); break;
                case 2: handle_single(&inp, 2); break;
                case 3: handle_comparison(&inp); break;
                case 4: handle_dp_table(&inp); break;
            }
        } else {
            printf("ERROR: Invalid menu option. Choose 0-5.\n");
        }
    }

    return 0;
}
