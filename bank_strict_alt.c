// bank_strict_alt.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>

typedef struct {
    int BankAccount;
    int Turn; // 0 = Parent's turn, 1 = Child's turn
} Shared;

static int rand_in(int lo, int hi) { return lo + rand() % (hi - lo + 1); }

int main(void) {
    Shared *sh = mmap(NULL, sizeof(*sh), PROT_READ | PROT_WRITE,
                      MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (sh == MAP_FAILED) { perror("mmap"); return 1; }
    sh->BankAccount = 0;
    sh->Turn = 0;

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return 1; }

    if (pid == 0) {
        // Child: Poor Student (Turn == 1)
        srand((unsigned)time(NULL) ^ (unsigned)getpid());
        for (int i = 0; i < 25; i++) {
            sleep(rand_in(0,5));
            int account = sh->BankAccount;
            while (sh->Turn != 1) { /* strict alternation spin */ }

            int balance = rand_in(0,50);
            printf("Poor Student needs $%d\n", balance);
            if (balance <= account) {
                account -= balance;
                printf("Poor Student: Withdraws $%d / Balance = $%d\n", balance, account);
            } else {
                printf("Poor Student: Not Enough Cash ($%d)\n", account);
            }

            sh->BankAccount = account;
            sh->Turn = 0;
            fflush(stdout);
        }
        _exit(0);
    } else {
        // Parent: Dear Old Dad (Turn == 0)
        srand((unsigned)time(NULL) ^ (unsigned)getpid());
        for (int i = 0; i < 25; i++) {
            sleep(rand_in(0,5));
            int account = sh->BankAccount;
            while (sh->Turn != 0) { /* strict alternation spin */ }

            if (account <= 100) {
                int balance = rand_in(0,100);
                if (balance % 2 == 0) {
                    account += balance;
                    printf("Dear old Dad: Deposits $%d / Balance = $%d\n", balance, account);
                } else {
                    printf("Dear old Dad: Doesn't have any money to give\n");
                }
            } else {
                printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", account);
            }

            sh->BankAccount = account;
            sh->Turn = 1;
            fflush(stdout);
        }
        wait(NULL);
    }
    munmap(sh, sizeof(*sh));
    return 0;
}
