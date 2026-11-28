import pandas as pd
import matplotlib.pyplot as plt

# 1. Загрузка таблицы замеров производительности
df_perf = pd.read_csv('../data/results.csv')
df_perf['Mean_ms'] = df_perf[['Run1_ms', 'Run2_ms', 'Run3_ms']].mean(axis=1)

# График 1: Зависимость времени выполнения от количества записей
plt.figure(figsize=(8, 5))
plt.plot(df_perf['Count'], df_perf['Mean_ms'], marker='o', linewidth=2, color='#1f77b4', label='Среднее время (мс)')
for x_val, y_val in zip(df_perf['Count'], df_perf['Mean_ms']):
    plt.annotate(f'{y_val:.2f} мс', (x_val, y_val), textcoords="offset points", xytext=(0, 8), ha='center')

plt.title('Зависимость времени анализа и очистки от числа записей в реестре')
plt.xlabel('Количество конфигурационных записей, шт.')
plt.ylabel('Время выполнения, мс')
plt.grid(True, linestyle='--', alpha=0.7)
plt.legend()
plt.tight_layout()
plt.savefig('../diagrams/graph1_time_vs_count.png', dpi=300)
plt.close()

# График 2: Распределение отобранных записей при TTL = 1, 7, 30 дней (всего 200 записей)
ttl_labels = ['TTL = 1 день', 'TTL = 7 дней', 'TTL = 30 дней']
expired_counts = [197, 176, 70]
active_counts = [3, 24, 130]

x = range(len(ttl_labels))
width = 0.35

plt.figure(figsize=(8, 5))
bars1 = plt.bar([i - width/2 for i in x], expired_counts, width, label='Просроченные (удалены)', color='#d62728')
bars2 = plt.bar([i + width/2 for i in x], active_counts, width, label='Действующие (сохранены)', color='#2ca02c')

for bar in bars1:
    plt.annotate(str(bar.get_height()), (bar.get_x() + bar.get_width()/2, bar.get_height()),
                 xytext=(0, 3), textcoords="offset points", ha='center', fontsize=9)
for bar in bars2:
    plt.annotate(str(bar.get_height()), (bar.get_x() + bar.get_width()/2, bar.get_height()),
                 xytext=(0, 3), textcoords="offset points", ha='center', fontsize=9)

plt.title('Результаты отбора записей в зависимости от срока действия (TTL)')
plt.xlabel('Конфигурация срока действия (TTL)')
plt.ylabel('Количество записей, шт.')
plt.ylim(0, 220)
plt.xticks(x, ttl_labels)
plt.grid(True, axis='y', linestyle='--', alpha=0.7)
plt.legend()
plt.tight_layout()
plt.savefig('../diagrams/graph2_ttl_distribution.png', dpi=300)
plt.close()

print("Графики успешно сохранены в diagrams/!")