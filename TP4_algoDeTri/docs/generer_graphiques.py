"""Generate one log-log SVG chart per input case from the TP4 result CSVs."""

from __future__ import annotations

import csv
import html
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RESULTS_DIR = ROOT / "resultats"
OUTPUT_DIR = Path(__file__).resolve().parent
SIZE_LIMIT = 100_000
SIZES = (
    1_000,
    5_000,
    10_000,
    20_000,
    32_000,
    50_000,
    64_000,
    100_000,
    128_000,
    200_000,
    256_000,
    400_000,
    512_000,
    800_000,
    1_024_000,
    2_048_000,
)
ALGORITHMS = (
    ("TriBulle_ms", "Tri bulle", "#2563eb"),
    ("TriGnome_ms", "Tri gnome", "#f97316"),
    ("TriRapide_ms", "Tri rapide", "#16a34a"),
    ("TriDistribution_ms", "Tri distribution", "#dc2626"),
    ("TriTas_ms", "Tri par tas", "#7c3aed"),
)
CASES = (
    ("tree", "Tableau déjà trié", "graphique_cas_trie.svg"),
    ("inverse", "Tableau trié en ordre inverse", "graphique_cas_inverse.svg"),
    ("random", "Tableau aléatoire", "graphique_cas_aleatoire.svg"),
)


def load_case(prefix: str) -> dict[int, dict[str, float]]:
    """Combine Mode 1 for small sizes with Mode 4 for larger sizes."""
    measurements: dict[int, dict[str, float]] = {}
    sources = (
        (RESULTS_DIR / f"resultats_{prefix}.csv", False),
        (RESULTS_DIR / f"resultats_{prefix}_grandes_tailles.csv", True),
    )

    for path, is_large_mode in sources:
        if not path.is_file():
            raise FileNotFoundError(f"Fichier de résultats introuvable : {path}")

        with path.open("r", newline="", encoding="utf-8-sig") as csv_file:
            for row in csv.DictReader(csv_file):
                size = int(row["Taille_N"])
                if (size > SIZE_LIMIT) != is_large_mode:
                    continue
                if size in measurements:
                    raise ValueError(f"Résultat en double pour {prefix}, N={size}")

                values: dict[str, float] = {}
                for column, label, _color in ALGORITHMS:
                    raw_value = (row.get(column) or "").strip()
                    if not raw_value:
                        raise ValueError(
                            f"Mesure manquante pour {prefix}, N={size}, {label}"
                        )
                    value = float(raw_value)
                    if not math.isfinite(value) or value <= 0:
                        raise ValueError(
                            f"Mesure invalide pour {prefix}, N={size}, {label}: {raw_value}"
                        )
                    values[column] = value
                measurements[size] = values

    expected = set(SIZES)
    actual = set(measurements)
    if actual != expected:
        missing = sorted(expected - actual)
        unexpected = sorted(actual - expected)
        raise ValueError(
            f"Tailles incorrectes pour {prefix}; manquantes={missing}, "
            f"inattendues={unexpected}"
        )
    return measurements


def format_size(size: int) -> str:
    return f"{size:,}".replace(",", " ")


def format_log_tick(exponent: int) -> str:
    if exponent < 0:
        return f"{10.0 ** exponent:g}".replace(".", ",")
    return f"{10 ** exponent:,}".replace(",", " ")


def make_chart(
    title: str, measurements: dict[int, dict[str, float]]
) -> str:
    width, height = 1280, 840
    left, right, top, bottom = 115, 45, 145, 640
    plot_width = width - left - right
    plot_height = bottom - top

    min_log_x = math.log10(min(SIZES))
    max_log_x = math.log10(max(SIZES))
    all_values = [
        measurements[size][column]
        for size in SIZES
        for column, _label, _color in ALGORITHMS
    ]
    if not all_values:
        raise ValueError(f"Aucune mesure disponible pour le graphique : {title}")
    min_log_y = math.floor(math.log10(min(all_values)))
    max_log_y = math.ceil(math.log10(max(all_values)))
    if min_log_y == max_log_y:
        max_log_y += 1

    def x_position(size: int) -> float:
        return left + (math.log10(size) - min_log_x) / (max_log_x - min_log_x) * plot_width

    def y_position(value: float) -> float:
        return bottom - (math.log10(value) - min_log_y) / (max_log_y - min_log_y) * plot_height

    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
        f'viewBox="0 0 {width} {height}" role="img">',
        f"<title>{html.escape(title)} — temps selon la taille</title>",
        "<style>text{font-family:Arial,sans-serif;fill:#222} "
        ".grid{stroke:#d9dee7;stroke-width:1} .axis{stroke:#303846;stroke-width:1.5} "
        ".tick{font-size:12px} .series{fill:none;stroke-width:2.6;stroke-linejoin:round;"
        "stroke-linecap:round}</style>",
        f'<text x="{width / 2}" y="35" text-anchor="middle" font-size="24" '
        f'font-weight="bold">{html.escape(title)}</text>',
        f'<text x="{width / 2}" y="64" text-anchor="middle" font-size="15">'
        "Temps d’exécution selon N — axes logarithmiques, temps en ms</text>",
    ]

    legend_y = 105
    legend_slot = plot_width / len(ALGORITHMS)
    for index, (_column, label, color) in enumerate(ALGORITHMS):
        x = left + index * legend_slot
        parts.append(
            f'<line x1="{x:.1f}" y1="{legend_y}" x2="{x + 25:.1f}" '
            f'y2="{legend_y}" stroke="{color}" stroke-width="3"/>'
        )
        parts.append(
            f'<text x="{x + 33:.1f}" y="{legend_y + 5}" font-size="14">'
            f"{html.escape(label)}</text>"
        )

    for exponent in range(min_log_y, max_log_y + 1):
        value = 10.0**exponent
        y = y_position(value)
        parts.append(
            f'<line class="grid" x1="{left}" y1="{y:.2f}" x2="{width - right}" '
            f'y2="{y:.2f}"/>'
        )
        parts.append(
            f'<text class="tick" x="{left - 12}" y="{y + 4:.2f}" '
            f'text-anchor="end">{format_log_tick(exponent)}</text>'
        )

    first_x_exponent = math.ceil(min_log_x)
    last_x_exponent = math.floor(max_log_x)
    for exponent in range(first_x_exponent, last_x_exponent + 1):
        value = 10**exponent
        x = x_position(value)
        parts.append(
            f'<line class="grid" x1="{x:.2f}" y1="{top}" x2="{x:.2f}" '
            f'y2="{bottom}"/>'
        )

    parts.extend(
        (
            f'<line class="axis" x1="{left}" y1="{top}" x2="{left}" y2="{bottom}"/>',
            f'<line class="axis" x1="{left}" y1="{bottom}" '
            f'x2="{width - right}" y2="{bottom}"/>',
        )
    )

    for size in SIZES:
        x = x_position(size)
        parts.append(
            f'<line class="axis" x1="{x:.2f}" y1="{bottom}" '
            f'x2="{x:.2f}" y2="{bottom + 5}"/>'
        )
        parts.append(
            f'<text class="tick" transform="translate({x:.2f},{bottom + 20}) '
            f'rotate(-45)" text-anchor="end">{format_size(size)}</text>'
        )

    for column, _label, color in ALGORITHMS:
        points = [
            (x_position(size), y_position(measurements[size][column]))
            for size in SIZES
        ]
        path_data = " ".join(
            f"{'M' if index == 0 else 'L'} {x:.2f} {y:.2f}"
            for index, (x, y) in enumerate(points)
        )
        parts.append(f'<path class="series" d="{path_data}" stroke="{color}"/>')
        for x, y in points:
            parts.append(
                f'<circle cx="{x:.2f}" cy="{y:.2f}" r="3.5" '
                f'fill="{color}" stroke="white" stroke-width="1"/>'
            )

    parts.extend(
        (
            f'<text x="{width / 2}" y="755" text-anchor="middle" font-size="12">'
            "Les temps sont exprimés en millisecondes."
            "</text>",
            f'<text x="{left + plot_width / 2:.1f}" y="805" text-anchor="middle" '
            'font-size="16">Taille du tableau N</text>',
            f'<text transform="translate(25,{top + plot_height / 2:.1f}) rotate(-90)" '
            'text-anchor="middle" font-size="16">Temps (ms, échelle logarithmique)</text>',
            "</svg>",
        )
    )
    return "\n".join(parts) + "\n"


def main() -> None:
    for prefix, title, filename in CASES:
        measurements = load_case(prefix)
        output_path = OUTPUT_DIR / filename
        output_path.write_text(make_chart(title, measurements), encoding="utf-8")
        print(f"Graphique généré : {output_path}")


if __name__ == "__main__":
    main()
