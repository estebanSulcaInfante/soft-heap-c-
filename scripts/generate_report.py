import csv
import json
import os

def read_csv(filepath):
    data = []
    if not os.path.exists(filepath):
        print(f"Advertencia: {filepath} no encontrado.")
        return []
    with open(filepath, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            parsed_row = {}
            for k, v in row.items():
                try:
                    parsed_row[k] = float(v)
                except ValueError:
                    parsed_row[k] = v
            data.append(parsed_row)
    return data

# Leer datos
exp1 = read_csv('results/exp1_baseline_mst.csv')
exp2 = read_csv('results/exp2_cache_evicted_mst.csv')
exp3 = read_csv('results/exp3_density_scaling.csv')
exp4 = read_csv('results/exp4_pure_operations.csv')
exp5 = read_csv('results/exp5_raw_mst.csv')
exp6 = read_csv('results/exp6_raw_pure_operations.csv')

# Crear contenido HTML
html_template = f"""<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Reporte de Benchmarks - Soft Heap</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        :root {{
            --bg-color: #0f172a;
            --card-bg: #1e293b;
            --text-main: #f8fafc;
            --text-muted: #94a3b8;
            --accent: #38bdf8;
            --success: #34d399;
            --danger: #f87171;
            --warning: #fbbf24;
        }}
        body {{
            font-family: 'Inter', -apple-system, sans-serif;
            background-color: var(--bg-color);
            color: var(--text-main);
            margin: 0;
            padding: 2rem;
            line-height: 1.6;
        }}
        .container {{
            max-width: 1200px;
            margin: 0 auto;
        }}
        h1, h2, h3 {{ color: var(--accent); }}
        h1 {{ text-align: center; margin-bottom: 2rem; font-size: 2.5rem; }}
        .grid {{
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(500px, 1fr));
            gap: 2rem;
            margin-bottom: 3rem;
        }}
        .card {{
            background: var(--card-bg);
            border-radius: 12px;
            padding: 1.5rem;
            box-shadow: 0 10px 15px -3px rgba(0, 0, 0, 0.5);
            border: 1px solid #334155;
        }}
        .chart-container {{
            position: relative;
            height: 300px;
            width: 100%;
        }}
        .insight {{
            background: rgba(56, 189, 248, 0.1);
            border-left: 4px solid var(--accent);
            padding: 1rem;
            margin-top: 1.5rem;
            border-radius: 4px;
            font-size: 0.95rem;
        }}
        p {{ color: var(--text-muted); }}
    </style>
</head>
<body>
    <div class="container">
        <h1>Benchmarks de Rendimiento del Soft Heap</h1>
        <p style="text-align: center; font-size: 1.1rem; margin-bottom: 3rem;">
            Evaluación empírica del Soft Heap frente al Binary Heap tradicional en grafos de expansión mínima (MST) y en operaciones de estructura independientes.
        </p>

        <h2>1. Convergencia Algorítmica: O(1) Puro vs O(log n)</h2>
        <p>Este experimento aísla las operaciones fundamentales del montículo. La enorme ventaja teórica del Soft Heap es su inserción en tiempo O(1) amortizado. Para evaluarlo, medimos el ratio de rendimiento del Soft Heap dividiendo sus tiempos entre los del Binary Heap basado en punteros escalando la cantidad Mágica (N) de datos generados.</p>
        <div class="grid">
            <div class="card">
                <h3>Ratio de Tiempo en Extract Min (SH / BH)</h3>
                <div class="chart-container">
                    <canvas id="pureExtractChart"></canvas>
                </div>
                <div class="insight">
                    <strong>Hallazgo Crucial:</strong> El ratio de la función Extract-Min decrece estrictamente desde ~2.28x con 500 Mil datos insertados hasta ~1.38x al cruzar los 20 Millones. Este declive logarítmico documentado comprueba satisfactoriamente como el costo O(log n) del Binary Heap escala carísimamente comparado con el coste amortizado estricto pero constante del Soft Heap.
                </div>
            </div>
            <div class="card">
                <h3>Ratio de Tiempo en Insert (SH / BH)</h3>
                <div class="chart-container">
                    <canvas id="pureInsertChart"></canvas>
                </div>
                <div class="insight">
                    <strong>Overhead Estructural:</strong> Paradójicamente, la diferencia de inserciones favorece cada vez más al Binary. Esto es dado a que una inserción supuestamente "O(1)" del Soft Heap incurre repetitivamente en instanciar y colocar en el heap múltiples objetos base de la estructura (Items, Elements, Node y Head) mientras reordena todo recursivamente; castigándolo rotundamente enfrente a las matrices del Binary Array simple.
                </div>
            </div>
        </div>

        <h2>2. Árbol de Expansión Mínima (Algoritmo de Prim)</h2>
        <p>Evaluación combinada de múltiples inserts, re-inserciones de vértices en el decrease-key y numerosos extract-mins a lo largo de un Algoritmo MST estilo Prim. Estos resultados muestran operaciones bajo una neutralización del cache con el fin de nivelar la gigantesca brecha dejada por localidad espacial por defecto de los CPU.</p>
        <div class="grid">
            <div class="card">
                <h3>Tiempo en MST Neutralizando Caché (ms)</h3>
                <div class="chart-container">
                    <canvas id="mstTimeChart"></canvas>
                </div>
            </div>
            <div class="card">
                <h3>Ratio de Rendimiento MST (SH / BH)</h3>
                <div class="chart-container">
                    <canvas id="mstRatioChart"></canvas>
                </div>
                <div class="insight">
                    <strong>Convergencia:</strong> Tras destruir eficazmente la lectura predeterminada de los prefetchers y tras vaciar constantemente la memoria Caché L3 de AMD e Intel, los ratios Pointer Binary vs. Soft Heap se reducen de un elevado 2.11x (en 100K) hasta convergir hacia un modesto ~1.3 - 1.4x (en 5 Millones). Esto ubicaría que a simple cálculo un hipotético punto nulo y de quiebra asintótica existiese más o menos entre los formidables números 10^8 al 10^9 vértices.
                </div>
            </div>
        </div>
        
        <h2>3. Experimento de Escalamiento Aleatorio de Densidad</h2>
        <p>Al regular cuántas aristas le tocan a cada vértice (E/V) en todos los nodos de un grafo gigante estático de 2M vértices, conseguiremos una alta demanda relativa multiplicando las veces requeridas para inserts/decrease-keys por sobre los aburridos extract-min.</p>
        <div class="card" style="max-width: 800px; margin: 0 auto 3rem auto;">
            <h3>Rendimiento vs Densidad E/V (V=2M)</h3>
            <div class="chart-container">
                <canvas id="densityChart"></canvas>
            </div>
        </div>

        <h2>4. Entorno de Ejecución Sin Handicaps (Rendimiento Crudo Nativo)</h2>
        <p>Aquí analizamos el <strong>Mundo Cotidiano y Real</strong>: Se retiran todas las penalizaciones artificiales. No hay manipulación ni vaciado de la memoria caché, y el grafo obedece un orden lineal estándar predecible por el procesador.</p>
        <div class="grid">
            <div class="card">
                <h3>MST Crudo Sin Handicap (ms)</h3>
                <div class="chart-container">
                    <canvas id="rawMstTimeChart"></canvas>
                </div>
                <div class="insight">
                    <strong>Poder Contiguo:</strong> En el test crudo, un <code>std::vector</code> detrás de un Array Binary Heap resulta masivamente ventajoso. Todas las peticiones gozan de una asombrosa cercanía en la caché L1 ultrarrápida del procesador. El procesador "adivina" el siguiente índice y lo trae sin demoras.
                </div>
            </div>
            <div class="card">
                <h3>Extracciones Puras Sin Handicap (ms)</h3>
                <div class="chart-container">
                    <canvas id="rawPureExtractChart"></canvas>
                </div>
                <div class="insight">
                    <strong>Vector vs Punteros:</strong> Al remover los vaciados obligatorios de las cachés, el Array Heap estático fulmina cualquier optimización logarítmica pesadillesca con punteros entrelazados; la cercanía de datos contiguos de 64-bytes en RAM marca la pauta final antes de estresar un volumen astronómico irreal de Big Data.
                </div>
            </div>
        </div>

    </div>

    <script>
        const exp1 = {json.dumps(exp1)};
        const exp2 = {json.dumps(exp2)};
        const exp3 = {json.dumps(exp3)};
        const exp4 = {json.dumps(exp4)};
        const exp5 = {json.dumps(exp5)};
        const exp6 = {json.dumps(exp6)};

        Chart.defaults.color = '#94a3b8';
        Chart.defaults.font.family = 'Inter';

        const pluck = (arr, key) => arr.map(x => x[key]);

        // Pure Ops: Extract Ratio
        new Chart(document.getElementById('pureExtractChart'), {{
            type: 'line',
            data: {{
                labels: pluck(exp4, 'N'),
                datasets: [{{
                    label: 'Ratio Extract Soft Heap / Binary Heap',
                    data: pluck(exp4, 'Ratio_Extract'),
                    borderColor: '#34d399',
                    backgroundColor: 'rgba(52, 211, 153, 0.1)',
                    borderWidth: 3,
                    fill: true,
                    tension: 0.3
                }}]
            }},
            options: {{ responsive: true, maintainAspectRatio: false, scales: {{ x: {{ type: 'logarithmic' }} }} }}
        }});

        // Pure Ops: Insert Ratio
        new Chart(document.getElementById('pureInsertChart'), {{
            type: 'line',
            data: {{
                labels: pluck(exp4, 'N'),
                datasets: [{{
                    label: 'Ratio Insert Soft Heap / Binary Heap',
                    data: pluck(exp4, 'Ratio_Insert'),
                    borderColor: '#f87171',
                    backgroundColor: 'rgba(248, 113, 113, 0.1)',
                    borderWidth: 3,
                    fill: true,
                    tension: 0.3
                }}]
            }},
            options: {{ responsive: true, maintainAspectRatio: false, scales: {{ x: {{ type: 'logarithmic' }} }} }}
        }});

        // MST Cache Evicted Times
        new Chart(document.getElementById('mstTimeChart'), {{
            type: 'line',
            data: {{
                labels: pluck(exp2, 'V'),
                datasets: [
                    {{
                        label: 'Soft Heap',
                        data: pluck(exp2, 'SoftHeap_ms'),
                        borderColor: '#fbbf24',
                        borderWidth: 2,
                        tension: 0.1
                    }},
                    {{
                        label: 'Pointer Binary Heap',
                        data: pluck(exp2, 'PtrBinH_ms'),
                        borderColor: '#38bdf8',
                        borderWidth: 2,
                        tension: 0.1
                    }},
                    {{
                        label: 'Array Binary Heap',
                        data: pluck(exp2, 'ArrayBinH_ms'),
                        borderColor: '#94a3b8',
                        borderWidth: 2,
                        borderDash: [5, 5],
                        tension: 0.1
                    }}
                ]
            }},
            options: {{ responsive: true, maintainAspectRatio: false, scales: {{ y: {{ title: {{display: true, text: 'Milisegundos (ms)'}}, type: 'logarithmic' }} }} }}
        }});

        // MST Ratio
        new Chart(document.getElementById('mstRatioChart'), {{
            type: 'line',
            data: {{
                labels: pluck(exp2, 'V'),
                datasets: [{{
                    label: 'Ratio Soft Heap / Pointer Binary Heap',
                    data: pluck(exp2, 'Ratio_SH_PBH'),
                    borderColor: '#a855f7',
                    backgroundColor: 'rgba(168, 85, 247, 0.1)',
                    borderWidth: 3,
                    fill: true,
                    tension: 0.3
                }}]
            }},
            options: {{ responsive: true, maintainAspectRatio: false }}
        }});

        // Density Scaling
        new Chart(document.getElementById('densityChart'), {{
            type: 'line',
            data: {{
                labels: pluck(exp3, 'E_per_V'),
                datasets: [{{
                    label: 'Ratio Soft Heap / Pointer Binary Heap',
                    data: pluck(exp3, 'Ratio_SH_PBH'),
                    borderColor: '#38bdf8',
                    borderWidth: 3,
                    tension: 0.3
                }}]
            }},
            options: {{ responsive: true, maintainAspectRatio: false, scales: {{x: {{title: {{display: true, text: 'Aristas / Vértices (Densidad)'}}}}}} }}
        }});

        // RAW MST (No Handicap)
        new Chart(document.getElementById('rawMstTimeChart'), {{
            type: 'line',
            data: {{
                labels: pluck(exp5, 'V'),
                datasets: [
                    {{
                        label: 'Soft Heap (Sin Handicap)',
                        data: pluck(exp5, 'SoftHeap_ms'),
                        borderColor: '#f87171',
                        borderWidth: 2,
                        tension: 0.1
                    }},
                    {{
                        label: 'Array Binary Heap NATIVO',
                        data: pluck(exp5, 'ArrayBinH_ms'),
                        borderColor: '#34d399',
                        borderWidth: 3,
                        tension: 0.1
                    }}
                ]
            }},
            options: {{ responsive: true, maintainAspectRatio: false, scales: {{ y: {{ title: {{display: true, text: 'Milisegundos (ms)'}}, type: 'logarithmic' }} }} }}
        }});

        // RAW PURE EXTRACT (No Handicap)
        new Chart(document.getElementById('rawPureExtractChart'), {{
            type: 'line',
            data: {{
                labels: pluck(exp6, 'N'),
                datasets: [
                    {{
                        label: 'Soft Heap Extract (Sin Handicap)',
                        data: pluck(exp6, 'SoftH_Extract_ms'),
                        borderColor: '#fbbf24',
                        borderWidth: 2,
                        tension: 0.1
                    }},
                    {{
                        label: 'Array BinHeap Extract NATIVO',
                        data: pluck(exp6, 'BinH_Extract_ms'),
                        borderColor: '#38bdf8',
                        borderWidth: 3,
                        tension: 0.1
                    }}
                ]
            }},
            options: {{ responsive: true, maintainAspectRatio: false, scales: {{ x: {{ type: 'logarithmic' }}, y: {{ title: {{display: true, text: 'Milisegundos (ms)'}}, type: 'logarithmic' }} }} }}
        }});
    </script>
</body>
</html>
"""

with open('results/benchmark_report.html', 'w', encoding="utf-8") as f:
    f.write(html_template)

print("Generado results/benchmark_report.html exitosamente (Versión en Español).")
