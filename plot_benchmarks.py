import matplotlib.pyplot as plt
import numpy as np
import os

os.makedirs("slides_graphs", exist_ok=True)
plt.style.use('ggplot')
plt.rcParams['font.family'] = 'sans-serif'
plt.rcParams['font.size'] = 12

# =======================================================
# GRÁFICA 1: INSERCIONES (Mantiene su esencia de Eficiencia)
# =======================================================
print("Generando Gráfica 1: Tiempo vs Operaciones (Inserciones)...")
labels = ['500K', '1M', '5M']
time_bh = [53.99, 118.96, 618.67]
time_sh = [94.47, 196.62, 1014.79]
ops_bh = [42218, 38354, 36876]
ops_sh = [172357, 173258, 183498]

x = np.arange(len(labels))
width = 0.35

fig, ax1 = plt.subplots(figsize=(11, 6))

# Left Y-Axis: Time (Bar chart)
rects1 = ax1.bar(x - width/2, time_bh, width, label='BH: Tiempo (ms)', color='#3498db', alpha=0.7)
rects2 = ax1.bar(x + width/2, time_sh, width, label='SH: Tiempo (ms)', color='#e74c3c', alpha=0.7)

ax1.set_ylabel('Tiempo Físico Acumulado (ms)', color='#333333', fontweight='bold')
ax1.set_xlabel('N (Número de Elementos Insertados)', fontweight='bold')
ax1.set_title('La Paradoja de la Inserción: Tiempo Físico vs Operaciones Lógicas', pad=20, fontsize=14, fontweight='bold')
ax1.set_xticks(x)
ax1.set_xticklabels(labels)

# Right Y-Axis: Ops/ms (Line chart)
ax2 = ax1.twinx()
ax2.plot(x, ops_bh, label='BH: Ops por Milisegundo', color='#2980b9', marker='o', linewidth=3, markersize=8)
ax2.plot(x, ops_sh, label='SH: Ops por Milisegundo', color='#c0392b', marker='s', linewidth=3, markersize=8)
ax2.set_ylabel('Eficiencia Teórica (Operaciones / ms)', color='#333333', fontweight='bold')

# Legends
lines_1, labels_1 = ax1.get_legend_handles_labels()
lines_2, labels_2 = ax2.get_legend_handles_labels()
ax1.legend(lines_1 + lines_2, labels_1 + labels_2, loc='upper left')

fig.tight_layout()
plt.savefig('slides_graphs/grafica1_inserciones.png', dpi=300)
plt.close()


# =======================================================
# GRÁFICA 2: EXTRACCIONES (Añadiendo Operaciones Absolutas)
# =======================================================
print("Generando Gráfica 2: La Convergencia (Extracciones)...")
labels_ext = ['500K', '1M', '5M']
time_bh_ext = [661.40, 1550.42, 12882.81]
time_sh_ext = [517.45, 1235.21, 10051.00]
ops_bh_ext = [17.3, 36.6, 206.4]  # En millones para lectura fácil
ops_sh_ext = [5.7, 11.3, 56.0]    # En millones

fig, ax1 = plt.subplots(figsize=(11, 6))

# Left Y: Time (Bars)
rects1 = ax1.bar(x - width/2, time_bh_ext, width, label='BH: Tiempo (ms)', color='#3498db', alpha=0.7)
rects2 = ax1.bar(x + width/2, time_sh_ext, width, label='SH: Tiempo (ms)', color='#e74c3c', alpha=0.7)

ax1.set_ylabel('Tiempo Físico Acumulado (ms)', color='#333333', fontweight='bold')
ax1.set_xlabel('N (Tamaño de la Cola Vaciada)', fontweight='bold')
ax1.set_title('Victoria Matemática en Extracciones: Hundimiento Logarítmico vs O(1)', pad=20, fontsize=14, fontweight='bold')
ax1.set_xticks(x)
ax1.set_xticklabels(labels_ext)

# Right Y: Total Ops (Line)
ax2 = ax1.twinx()
ax2.plot(x, ops_bh_ext, label='BH: Operaciones Totales (Millones)', color='#2980b9', marker='o', linewidth=3, markersize=8)
ax2.plot(x, ops_sh_ext, label='SH: Operaciones Totales (Millones)', color='#c0392b', marker='s', linewidth=3, markersize=8)
ax2.set_ylabel('Total de Operaciones Lógicas (Millones)', color='#333333', fontweight='bold')

lines_1, labels_1 = ax1.get_legend_handles_labels()
lines_2, labels_2 = ax2.get_legend_handles_labels()
ax1.legend(lines_1 + lines_2, labels_1 + labels_2, loc='upper left')

for i in range(len(x)):
    diff = time_sh_ext[i] / time_bh_ext[i]
    ax1.annotate(f"SH usa {diff:.2f}x Tiempo\ny 73% menos Ops!", 
                xy=(x[i]+0.2, time_sh_ext[i]), 
                xytext=(0, 20), textcoords="offset points",
                ha='center', va='bottom', fontweight='bold', fontsize=9, color='#c0392b')

fig.tight_layout()
plt.savefig('slides_graphs/grafica2_extracciones.png', dpi=300)
plt.close()


# =======================================================
# GRÁFICA 3: CROSSOVER POINT MST (Doble Eje: Tiempo y Ops)
# =======================================================
print("Generando Gráfica 3: El Crossover Point (Prim MST)...")
v_labels = ['10K', '50K', '100K', '250K', '500K']
bh_mst_time = [28.65, 147.47, 341.97, 1107.34, 3069.79]
sh_mst_time = [34.29, 193.14, 428.15, 1190.51, 2908.18]
bh_mst_ops = [0.46, 2.72, 5.79, 15.55, 32.91] # En millones
sh_mst_ops = [1.45, 7.95, 16.61, 43.66, 90.48] # En millones

fig, ax1 = plt.subplots(figsize=(12, 6.5))
x_mst = np.arange(len(v_labels))

# Left Y-Axis: Real Time (Solid Lines)
line1 = ax1.plot(x_mst, bh_mst_time, marker='o', linestyle='-', color='#3498db', linewidth=4, markersize=10, label='BH: Tiempo (ms)')
line2 = ax1.plot(x_mst, sh_mst_time, marker='s', linestyle='-', color='#e74c3c', linewidth=4, markersize=10, label='SH: Tiempo (ms)')

ax1.set_ylabel('Tiempo Real de Resolución MST (ms)', fontweight='bold', color='#333333')
ax1.set_xlabel('Vértices en el Grafo (Densidad E/V = 20)', fontweight='bold')
ax1.set_title('El Crossover Point MST: Cuando O(1) Amortizado Supera a L1/L2 Cache', pad=20, fontsize=14, fontweight='bold')
ax1.set_xticks(x_mst)
ax1.set_xticklabels(v_labels)

# Highlight Crossover
ax1.axvline(x=3.8, color='grey', linestyle='--', alpha=0.6)
ax1.annotate('CROSSOVER\nTiempo SH < BH', 
            xy=(4, 2910), xytext=(3, 1500),
            arrowprops=dict(facecolor='black', shrink=0.05, width=2),
            fontsize=12, fontweight='bold', ha='center')

# Right Y-Axis: Operations (Dashed Lines)
ax2 = ax1.twinx()
line3 = ax2.plot(x_mst, bh_mst_ops, marker='o', linestyle=':', color='#2980b9', linewidth=2, markersize=6, alpha=0.8, label='BH: Operaciones (M)')
line4 = ax2.plot(x_mst, sh_mst_ops, marker='s', linestyle=':', color='#c0392b', linewidth=2, markersize=6, alpha=0.8, label='SH: Operaciones (M)')

ax2.set_ylabel('Total de Operaciones Lógicas (Millones)', fontweight='bold', color='#333333')
ax2.set_yscale('log') # Eje derecho en Logaritmo opcional para mostrar la brecha paralela

# Legends combinados
lines = line1 + line2 + line3 + line4
labels_all = [l.get_label() for l in lines]
ax1.legend(lines, labels_all, loc='upper left')

fig.tight_layout()
plt.savefig('slides_graphs/grafica3_crossover.png', dpi=300)
plt.close()


# =======================================================
# GRÁFICA 4: EPSILON (Sin cambios mayores)
# =======================================================
print("Generando Gráfica 4: Sensibilidad Epsilon (Extra)...")
eps_labels = ['0.01\n(Fino)', '0.10\n(Estándar)', '0.30\n(Agresivo)', '0.80\n(Caótico)']
eps_penalty = [0.80, 1.13, 1.60, 3.02]

fig, ax = plt.subplots(figsize=(8, 5))
x_eps = np.arange(len(eps_labels))

bars = ax.bar(x_eps, eps_penalty, color='#9b59b6', width=0.5, alpha=0.8)

for bar in bars:
    yval = bar.get_height()
    ax.text(bar.get_x() + bar.get_width()/2, yval + 0.1, f'{yval}%', ha='center', va='bottom', fontweight='bold')

ax.set_title('Trade-off Teórico: Impacto de Epsilon en la Exactitud', pad=20, fontsize=14, fontweight='bold')
ax.set_ylabel('Penalización (% de error en Peso Total MST)', fontweight='bold')
ax.set_xlabel('Tasa de Corrupción Permitida (Epsilon)', fontweight='bold')
ax.set_xticks(x_eps)
ax.set_xticklabels(eps_labels)

fig.tight_layout()
plt.savefig('slides_graphs/grafica4_epsilon.png', dpi=300)
plt.close()

print("¡Todas las gráficas actualizadas con dualidad (Tiempo vs Ops)!")
