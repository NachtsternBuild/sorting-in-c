//! Laufzeitvergleich von Selection Sort, Insertion Sort und Quicksort.
//! Erst Kontrolldrucke für ein kleines N, danach die Zeitmessung.

use std::env;
use std::fs::{
	self, 
	File
};
use std::hint::black_box;
use std::io::{
	self, 
	Write
};
use std::process::ExitCode;
use std::time::Instant;

use gnuplot::{
	AlignType, 
	AxesCommon, 
	Coordinate, 
	Figure, 
	LegendOption, 
	PlotOption
};
use rand::seq::SliceRandom;

const REPEATS: u32 = 50;
const TRACE_N: usize = 20;
const SIZES: [usize; 5] = [100, 1000, 10000, 20000, 50000];
const CSV_FILE: &str = "sorting.csv";
const PNG_FILE: &str = "sorting.png";

type SortFn = fn(&mut [i32], bool);

/// Füllt `a` mit 0..n-1 in zufälliger Reihenfolge.
fn create_dataset(a: &mut [i32]) {
    for (i, x) in a.iter_mut().enumerate() {
        *x = i as i32;
    }
    a.shuffle(&mut rand::rng());
}

fn format_array(a: &[i32]) -> String {
    a.iter().map(i32::to_string).collect::<Vec<_>>().join(" ")
}

/// Sucht je Durchlauf das Minimum des Rests und tauscht es nach vorne. O(n^2)
fn selection_sort(a: &mut [i32], trace: bool) {
    for i in 0..a.len().saturating_sub(1) {
        let mut min_index = i;
        for j in i + 1..a.len() {
            if a[j] < a[min_index] {
                min_index = j;
            }
        }
        a.swap(i, min_index);

        if trace {
            println!("Durchlauf {:2}: {}", i + 1, format_array(a));
        }
    }
}

/// Fügt jedes Element in den bereits sortierten linken Teil ein. O(n^2)
fn insertion_sort(a: &mut [i32], trace: bool) {
    for i in 1..a.len() {
        let key = a[i];
        let mut j = i;
        while j > 0 && a[j - 1] > key {
            a[j] = a[j - 1];
            j -= 1;
        }
        a[j] = key;

        if trace {
            println!("Einfügen von {key}: {}", format_array(a));
        }
    }
}

/// Hoare-Partitionierung mit dem mittleren Element als Pivot.
/// Rückgabe j: alle Werte in [low..=j] sind <= allen Werten in [j+1..=high].
fn partition(a: &mut [i32], low: usize, high: usize) -> usize {
    let pivot = a[low + (high - low) / 2];
    let (mut i, mut j) = (low, high);

    loop {
        while a[i] < pivot {
            i += 1;
        }
        while a[j] > pivot {
            j -= 1;
        }
        if i >= j {
            return j;
        }
        a.swap(i, j);
        i += 1;
        j -= 1;
    }
}

/// Im Mittel O(n log n), im schlechtesten Fall O(n^2).
fn quicksort_recursive(a: &mut [i32], low: usize, high: usize, trace: bool) {
    if low >= high {
        return;
    }
    
    let split = partition(a, low, high);

    if trace {
        println!(
            "Partition [{low}..{high}], geteilt bei {split}: {}",
            format_array(a)
        );
    }

    quicksort_recursive(a, low, split, trace);
    quicksort_recursive(a, split + 1, high, trace);
}

fn quick_sort(a: &mut [i32], trace: bool) {
    if a.len() > 1 {
        quicksort_recursive(a, 0, a.len() - 1, trace);
    }
}

/// Zeigt alle Verfahren Schritt für Schritt auf demselben Datensatz.
fn run_trace() {
    let mut original = [0; TRACE_N];
    create_dataset(&mut original);

    println!("Kontrolldrucke für N = {TRACE_N}");
    println!("Ausgangsdatensatz: {}", format_array(&original));

    let algorithms: [(&str, SortFn); 3] = [
        ("Sortieren durch Auswahl", selection_sort),
        ("Sortieren durch Einfügen", insertion_sort),
        ("Quicksort", quick_sort),
    ];
    
    for (name, sort) in algorithms {
        println!("\n***** {name} *****");
        let mut work = original;
        sort(&mut work, true);
        println!("Ergebnis: {}", format_array(&work));
    }
}

/// Sortiert eine frische Kopie von `source` und gibt die Laufzeit in Sekunden zurück.
fn measure(sort: SortFn, source: &[i32], work: &mut [i32]) -> f64 {
    work.copy_from_slice(source);
    let start = Instant::now();
    sort(black_box(&mut *work), false);
    let seconds = start.elapsed().as_secs_f64();
    
    // außerhalb der Zeitmessung prüfen, ob wirklich sortiert wurde
    assert!(black_box(&*work).is_sorted());
    seconds
}

/// Misst alle Größen aus `SIZES`, gibt Mittelwerte aus und schreibt die CSV.
fn run_benchmarks() -> io::Result<Vec<[f64; 3]>> {
    let mut csv = File::create(CSV_FILE)?;
    writeln!(csv, "N,SelectionSort,InsertionSort,QuickSort")?;

    println!("\nLaufzeitmessung: Mittelwert aus {REPEATS} Datensätzen je Größe");
    println!("Alle Zeiten in Sekunden.\n");
    println!(
        "{:<10} {:>18} {:>18} {:>18}",
        "N", "Selection Sort", "Insertion Sort", "Quicksort"
    );
    println!("{}", "-".repeat(74));

    let mut results = Vec::new();
    for n in SIZES {
        let mut source = vec![0; n];
        let mut work = vec![0; n];
        let mut totals = [0.0; 3];

        for _ in 0..REPEATS {
            create_dataset(&mut source);
            totals[0] += measure(selection_sort, &source, &mut work);
            totals[1] += measure(insertion_sort, &source, &mut work);
            totals[2] += measure(quick_sort, &source, &mut work);
        }

        let [selection, insertion, quick] = totals.map(|t| t / f64::from(REPEATS));
        println!("{n:<10} {selection:>18.9} {insertion:>18.9} {quick:>18.9}");
        writeln!(csv, "{n},{selection:.12},{insertion:.12},{quick:.12}")?;
        results.push([selection, insertion, quick]);
    }

    println!("\nMesswerte wurden in '{CSV_FILE}' gespeichert.");
    Ok(results)
}

/// Zeichnet die Mittelwerte aus `run_benchmarks` als PNG (braucht Gnuplot im PATH).
fn create_plot(results: &[[f64; 3]]) -> io::Result<()> {
    println!("Erstelle Diagramm mit Gnuplot...");

    let mut figure = Figure::new();
    let axes = figure.axes2d();
    axes.set_title("Laufzeitvergleich der Sortieralgorithmen", &[])
        .set_x_label("Anzahl der Elemente (N)", &[])
        .set_y_label("Mittlere Laufzeit in Sekunden (logarithmisch)", &[])
        .set_x_grid(true)
        .set_y_grid(true)
        .set_y_log(Some(10.0))
        .set_legend(
            Coordinate::Graph(0.02),
            Coordinate::Graph(0.98),
            &[LegendOption::Placement(
                AlignType::AlignLeft,
                AlignType::AlignTop,
            )],
            &[],
        );

    let series = [
        ("Selection Sort", 'O'),
        ("Insertion Sort", 'S'),
        ("Quicksort", 'T'),
    ];
    
    for (column, (name, symbol)) in series.into_iter().enumerate() {
        axes.lines_points(
            SIZES.map(|n| n as f64),
            results.iter().map(|r| r[column]),
            &[
                PlotOption::Caption(name),
                PlotOption::LineWidth(2.0),
                PlotOption::PointSymbol(symbol),
            ],
        );
    }

    // Die Crate ignoriert den Exit-Status von Gnuplot, deshalb zählt nur eine neue Datei.
    match fs::remove_file(PNG_FILE) {
        Err(e) if e.kind() != io::ErrorKind::NotFound => return Err(e),
        _ => {}
    }
    figure
        .save_to_png(PNG_FILE, 1200, 800)
        .map_err(io::Error::other)?;
        
    if fs::metadata(PNG_FILE).map_or(true, |m| m.len() == 0) {
        return Err(io::Error::other("Gnuplot hat kein Diagramm erzeugt"));
    }

    println!("Diagramm wurde als '{PNG_FILE}' gespeichert.");
    Ok(())
}

fn print_usage(program: &str) {
    println!("Verwendung: {program} [--plot]\n");
    println!("  --plot   Erstellt nach der Messung zusätzlich ein PNG-Diagramm.");
    println!("           Dafür muss Gnuplot installiert und im PATH sein.");
    println!("  --help   Zeigt diese Hilfe an.\n");
    println!("Die Messwerte werden immer als Tabelle ausgegeben und in {CSV_FILE} gespeichert.");
}

fn main() -> ExitCode {
    let mut args = env::args();
    let program = args.next().unwrap_or_else(|| "sorting-rs".into());
    let mut plot = false;

    for arg in args {
        match arg.as_str() {
            "--plot" => plot = true,
            "--help" => {
                print_usage(&program);
                return ExitCode::SUCCESS;
            }
            _ => {
                eprintln!("Unbekannte Option: {arg}\n");
                print_usage(&program);
                return ExitCode::FAILURE;
            }
        }
    }

    run_trace();

    let results = match run_benchmarks() {
        Ok(results) => results,
        Err(e) => {
            eprintln!("CSV-Datei konnte nicht geschrieben werden: {e}");
            return ExitCode::FAILURE;
        }
    };

    // Ein fehlendes Diagramm ist wie im C-Programm kein Abbruchgrund.
    if plot && let Err(e) = create_plot(&results) {
        eprintln!("Diagramm konnte nicht erstellt werden: {e}\nDie Messwerte bleiben erhalten.");
    }
    ExitCode::SUCCESS
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn all_algorithms_sort() {
        for n in [0, 1, 2, 3, 20, 500] {
            let mut data = vec![0; n];
            create_dataset(&mut data);
            let duplicates: Vec<i32> = data.iter().map(|x| x % 3).collect();

            for input in [data, duplicates] {
                let mut expected = input.clone();
                expected.sort();
                for sort in [selection_sort, insertion_sort, quick_sort] {
                    let mut actual = input.clone();
                    sort(&mut actual, false);
                    assert_eq!(actual, expected, "n = {n}");
                }
            }
        }
    }
}
