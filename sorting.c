/*
 * Laufzeitvergleich von Selection Sort, Insertion Sort und Quicksort.
 * Erst Kontrolldrucke für ein kleines N, danach die Zeitmessung.
 */

/* wird für clock_gettime() benötigt */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <unistd.h>
#endif

/* REPEATS: Messungen je Größe, TRACE_N: Größe für die Kontrolldrucke */
#define REPEATS 50
#define TRACE_N 20
#define CSV_FILE "sorting.csv"
#define GNUPLOT_FILE "sorting.gnuplot"
#define PNG_FILE "sorting.png"

static const int SIZES[] = {100, 1000, 10000, 20000, 50000};
static const size_t SIZE_COUNT = sizeof(SIZES) / sizeof(SIZES[0]);

typedef int64_t timestamp_ns;

/* Zeitstempel in Nanosekunden aus einer monotonen Uhr */
static timestamp_ns get_timestamp_ns(void)
{
#ifdef _WIN32
    LARGE_INTEGER counter;
    LARGE_INTEGER frequency;

    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);

    /* ganze Sekunden und Rest getrennt umrechnen, sonst läuft int64 über */
    return (timestamp_ns)(counter.QuadPart / frequency.QuadPart * 1000000000LL
        + counter.QuadPart % frequency.QuadPart * 1000000000LL / frequency.QuadPart);
#else
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) 
    {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }

    return (timestamp_ns)ts.tv_sec * 1000000000LL + ts.tv_nsec;
#endif
}

static double elapsed_seconds(timestamp_ns start, timestamp_ns end)
{
    return (double)(end - start) / 1e9;
}

static void print_array(const int a[], int n)
{
    for (int i = 0; i < n; ++i)
    {
        printf("%d%s", a[i], (i + 1 == n) ? "\n" : " ");
	}
}

static void swap(int *a, int *b)
{
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

/* Füllt a mit 0..n-1 in zufälliger Reihenfolge (Fisher-Yates) */
static void create_dataset(int a[], int n)
{
    for (int i = 0; i < n; ++i)
    {
        a[i] = i;
	}
	
    for (int i = n - 1; i > 0; --i) 
    {
        /* zwei Aufrufe, da RAND_MAX unter Windows nur 32767 sein kann */
        unsigned int r = ((unsigned int)rand() << 15) ^ (unsigned int)rand();
        int j = (int)(r % (unsigned int)(i + 1));
        swap(&a[i], &a[j]);
    }
}

/* Sucht je Durchlauf das Minimum des Rests und tauscht es nach vorne. O(n^2) */
static void selection_sort(int a[], int n, int trace)
{
    for (int i = 0; i < n - 1; ++i) 
    {
        int min_index = i;

        for (int j = i + 1; j < n; ++j) 
        {
            if (a[j] < a[min_index])
            {
                min_index = j;
            }
        }

        swap(&a[i], &a[min_index]);

        if (trace) 
        {
            printf("Durchlauf %2d: ", i + 1);
            print_array(a, n);
        }
    }
}

/* Fügt jedes Element in den bereits sortierten linken Teil ein. O(n^2) */
static void insertion_sort(int a[], int n, int trace)
{
    for (int i = 1; i < n; ++i) 
    {
        int key = a[i];
        int j = i - 1;

        while (j >= 0 && a[j] > key) 
        {
            a[j + 1] = a[j];
            --j;
        }
        a[j + 1] = key;

        if (trace) 
        {
            printf("Einfuegen von %d: ", key);
            print_array(a, n);
        }
    }
}

/*
 * Hoare-Partitionierung mit dem mittleren Element als Pivot.
 * Rückgabe j: alle Werte in [low..j] sind <= allen Werten in [j+1..high].
 */
static int partition(int a[], int low, int high)
{
    int pivot = a[low + (high - low) / 2];
    int i = low - 1;
    int j = high + 1;

    for (;;) 
    {
        do 
        { 
        	++i; 
        } while (a[i] < pivot);
        
        do 
        { 
        	--j; 
        } while (a[j] > pivot);

        if (i >= j) 
        {
            return j;
		}
		
        swap(&a[i], &a[j]);
    }
}

/* Im Mittel O(n log n), im schlechtesten Fall O(n^2) */
static void quicksort_recursive(int a[], int n, int low, int high, int trace)
{
    if (low >= high)
    {
        return;
	}
	
    int split = partition(a, low, high);

    if (trace) 
    {
        printf("Partition [%d..%d], geteilt bei %d: ", low, high, split);
        print_array(a, n);
    }

    quicksort_recursive(a, n, low, split, trace);
    quicksort_recursive(a, n, split + 1, high, trace);
}

static void quick_sort(int a[], int n, int trace)
{
    quicksort_recursive(a, n, 0, n - 1, trace);
}

/* Zeigt alle Verfahren Schritt für Schritt auf demselben Datensatz */
static void run_trace(void)
{
    int original[TRACE_N];
    int work[TRACE_N];

    create_dataset(original, TRACE_N);

    printf("Kontrolldrucke für N = %d\n", TRACE_N);
    printf("Ausgangsdatensatz: ");
    print_array(original, TRACE_N);

    printf("\n***** Sortieren durch Auswahl *****\n");
    for (int i = 0; i < TRACE_N; ++i) 
    {
    	work[i] = original[i];
    }
    
    selection_sort(work, TRACE_N, 1);
    printf("Ergebnis: ");
    print_array(work, TRACE_N);

    printf("\n***** Sortieren durch Einfügen *****\n");
    for (int i = 0; i < TRACE_N; ++i) 
    {
    	work[i] = original[i];
    }
    
    insertion_sort(work, TRACE_N, 1);
    printf("Ergebnis: ");
    print_array(work, TRACE_N);

    printf("\n***** Quicksort *****\n");
    for (int i = 0; i < TRACE_N; ++i) 
    {
    	work[i] = original[i];
    }
    
    quick_sort(work, TRACE_N, 1);
    printf("Ergebnis: ");
    print_array(work, TRACE_N);
}

/* Schreibt das Gnuplot-Skript; Rückgabe 1 bei Erfolg, 0 bei Fehler */
static int write_gnuplot_script(void)
{
    FILE *file = fopen(GNUPLOT_FILE, "w");
    if (file == NULL) 
    {
        perror("Gnuplot-Skript konnte nicht erstellt werden");
        return 0;
    }

    fprintf(file,
        "set terminal pngcairo size 1200,800 enhanced font 'Arial,11'\n"
        "set output '%s'\n"
        "set datafile separator comma\n"
        "set title 'Laufzeitvergleich der Sortieralgorithmen'\n"
        "set xlabel 'Anzahl der Elemente (N)'\n"
        "set ylabel 'Mittlere Laufzeit in Sekunden (logarithmisch)'\n"
        "set grid\n"
        "set key outside\n"
        "set logscale y\n"
        "set format y '%%g'\n"
        "plot '%s' every ::1 using 1:2 with linespoints linewidth 2 pointtype 7 title 'Selection Sort', \\\n"
        "     ''       every ::1 using 1:3 with linespoints linewidth 2 pointtype 5 title 'Insertion Sort', \\\n"
        "     ''       every ::1 using 1:4 with linespoints linewidth 2 pointtype 9 title 'Quicksort'\n",
        PNG_FILE, CSV_FILE);

    if (fclose(file) != 0) 
    {
        perror("Fehler beim Schreiben des Gnuplot-Skripts");
        return 0;
    }
    return 1;
}

/* Führt das Skript mit Gnuplot aus; Rückgabe 0 bei Erfolg */
static int run_gnuplot(void)
{
#ifdef _WIN32
    /* nur im PATH suchen: system() würde zuerst den aktuellen Ordner nehmen */
    char exe[MAX_PATH];
    const char *path = getenv("PATH");
    DWORD length = path ? SearchPathA(path, "gnuplot.exe", NULL, MAX_PATH, exe, NULL) : 0;

    if (length == 0 || length >= MAX_PATH)
    {
        return -1;
    }
    return (int)_spawnl(_P_WAIT, exe, "gnuplot", GNUPLOT_FILE, NULL);
#else
    return system("gnuplot " GNUPLOT_FILE);
#endif
}

static void print_usage(const char *program)
{
    printf("Verwendung: %s [--plot]\n\n", program);
    printf("  --plot   Erstellt nach der Messung zusätzlich ein PNG-Diagramm.\n");
    printf("           Dafuer muss Gnuplot installiert und im PATH sein.\n");
    printf("  --help   Zeigt diese Hilfe an.\n\n");
    printf("Die Messwerte werden immer als Tabelle ausgegeben und in %s gespeichert.\n", CSV_FILE);
}

/* Misst alle Größen aus SIZES, gibt Mittelwerte aus und schreibt die CSV */
static void run_benchmarks(int create_plot)
{
    FILE *csv = fopen(CSV_FILE, "w");
    if (csv == NULL) 
    {
        perror("CSV-Datei konnte nicht erstellt werden");
        exit(EXIT_FAILURE);
    }

    fprintf(csv, "N,SelectionSort,InsertionSort,QuickSort\n");

    printf("\nLaufzeitmessung: Mittelwert aus %d Datensätzen je Größe\n",
           REPEATS);
    printf("Alle Zeiten in Sekunden.\n\n");
    printf("%-10s %18s %18s %18s\n",
           "N", "Selection Sort", "Insertion Sort", "Quicksort");
    printf("--------------------------------------------------------------------------\n");

    for (size_t s = 0; s < SIZE_COUNT; ++s) 
    {
        int n = SIZES[s];
        int *source = malloc((size_t)n * sizeof(*source));
        int *work = malloc((size_t)n * sizeof(*work));

        if (source == NULL || work == NULL) 
        {
            fprintf(stderr, "Speicher konnte für N=%d nicht reserviert werden.\n", n);
            free(source);
            free(work);
            fclose(csv);
            exit(EXIT_FAILURE);
        }

        double total_selection = 0.0;
        double total_insertion = 0.0;
        double total_quick = 0.0;

        for (int run = 0; run < REPEATS; ++run) 
        {
            create_dataset(source, n);

            /* jedes Verfahren bekommt eine frische Kopie derselben Daten */
            for (int i = 0; i < n; ++i) 
            { 
            	work[i] = source[i];
            }
            
            timestamp_ns start, end;
            start = get_timestamp_ns();
            selection_sort(work, n, 0);
            end = get_timestamp_ns();
            total_selection += elapsed_seconds(start, end);

            for (int i = 0; i < n; ++i) 
            {
            	work[i] = source[i];
            }
            
            start = get_timestamp_ns();
            insertion_sort(work, n, 0);
            end = get_timestamp_ns();
            total_insertion += elapsed_seconds(start, end);

            for (int i = 0; i < n; ++i) 
            {
            	work[i] = source[i];
            }
            
            start = get_timestamp_ns();
            quick_sort(work, n, 0);
            end = get_timestamp_ns();
            total_quick += elapsed_seconds(start, end);
        }

        double avg_selection = total_selection / REPEATS;
        double avg_insertion = total_insertion / REPEATS;
        double avg_quick = total_quick / REPEATS;

        printf("%-10d %18.9f %18.9f %18.9f\n", n, avg_selection, avg_insertion, avg_quick);

        fprintf(csv, "%d,%.12f,%.12f,%.12f\n", n, avg_selection, avg_insertion, avg_quick);

        free(source);
        free(work);
    }

    if (fclose(csv) != 0) 
    {
        perror("Fehler beim Schließen der CSV-Datei");
        exit(EXIT_FAILURE);
    }

    printf("\nMesswerte wurden in '%s' gespeichert.\n", CSV_FILE);

    if (create_plot) 
    {
        if (!write_gnuplot_script()) 
        {
            fprintf(stderr, "Das Diagramm konnte nicht vorbereitet werden.\n");
            return;
        }

        printf("Erstelle Diagramm mit Gnuplot...\n");
        int status = run_gnuplot();

        if (status == 0) 
        {
            printf("Diagramm wurde als '%s' gespeichert.\n", PNG_FILE);
        } 
        
        else 
        {
            fprintf(stderr,
                    "Gnuplot konnte nicht gestartet werden.\n"
                    "Bitte Gnuplot installieren und sicherstellen, dass es im PATH liegt.\n"
                    "Die Messwerte und das Skript bleiben erhalten.\n");
        }
    }
}

int main(int argc, char *argv[])
{
    int create_plot = 0;

    for (int i = 1; i < argc; ++i) 
    {
        if (strcmp(argv[i], "--plot") == 0) 
        {
            create_plot = 1;
        } 
        
        else if (strcmp(argv[i], "--help") == 0) 
        {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        } 
        
        else 
        {
            fprintf(stderr, "Unbekannte Option: %s\n\n", argv[i]);
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    srand((unsigned int)time(NULL));

    run_trace();
    run_benchmarks(create_plot);

    return EXIT_SUCCESS;
}
