import matplotlib.pyplot as plt
import numpy as np

variants = ['SIMON-64/96', 'SIMON-64/128', 'SIMON-128/128']
ks_us  = [1328.76, 888.20, 3652.05]
enc_us = [855.94, 894.67, 1826.91]
dec_us = [745.63, 781.09, 1942.05]
key_ram = [168, 176, 544]
throughput_kbps = [74.77, 71.53, 70.06]
energy_uj = [64.20, 67.10, 137.02]

# Chart 1: Execution Time
x = np.arange(len(variants))
w = 0.25
plt.figure(figsize=(8, 4.5))
plt.bar(x - w, ks_us, width=w, label='Key Schedule', color='#4a5568')
plt.bar(x, enc_us, width=w, label='Encryption', color='#2b6cb0')
plt.bar(x + w, dec_us, width=w, label='Decryption', color='#38a169')
plt.xticks(x, variants)
plt.ylabel('Time (microseconds / block)')
plt.title('SIMON Execution Time on Arduino Uno (16 MHz)')
plt.legend()
plt.grid(axis='y', linestyle='--', alpha=0.5)
plt.tight_layout()
plt.savefig('simon_execution_time.png', dpi=300)
plt.show()

# Chart 2: Key RAM & Energy per Block
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10, 4))
ax1.bar(variants, key_ram, color='#805ad5')
ax1.set_title('Round-Key RAM Usage')
ax1.set_ylabel('Bytes')
ax1.grid(axis='y', linestyle='--', alpha=0.5)

ax2.bar(variants, energy_uj, color='#dd6b20')
ax2.set_title('Estimated Energy per Encrypted Block')
ax2.set_ylabel('Microjoules (uJ)')
ax2.grid(axis='y', linestyle='--', alpha=0.5)
plt.tight_layout()
plt.savefig('simon_ram_energy.png', dpi=300)
plt.show()

# Chart 3: Throughput Comparison
plt.figure(figsize=(7, 4))
plt.bar(variants, throughput_kbps, color='#319795', width=0.5)
plt.ylabel('Throughput (kbps)')
plt.title('SIMON Encryption Throughput on Arduino Uno')
plt.ylim(0, 90)
plt.grid(axis='y', linestyle='--', alpha=0.5)
plt.tight_layout()
plt.savefig('simon_throughput.png', dpi=300)
plt.show()
