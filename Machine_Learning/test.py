import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import seaborn as sns
from sklearn.tree import DecisionTreeClassifier
from sklearn.ensemble import RandomForestClassifier

print("--- 1. HUẤN LUYỆN LẠI MÔ HÌNH TRÊN DỮ LIỆU THẬT ---")
# 1A. Đọc và xử lý dữ liệu gốc
df_real = pd.read_excel(r'C:\Users\ADMIN\OneDrive\Desktop\BTL_IOT\data1.xlsx')
df_real['EtOH_smooth'] = df_real['EtOH'].rolling(5).mean()
df_real['TVOC_smooth'] = df_real['TVOC'].rolling(5).mean()
df_real['IAQ_lag1'] = df_real['IAQ'].shift(1)
df_real['IAQ_target'] = df_real['IAQ'].shift(-20).apply(lambda x: 5 if x>=5 else (np.nan if pd.isna(x) else int(x)))
df_real['Density_target'] = df_real['eCO2'].apply(lambda x: 0 if x<=600 else (1 if x<=1000 else 2))
df_real.dropna(inplace=True)

# 1B. Train mô hình IAQ (Decision Tree) và Density (Random Forest)
features_iaq = ['T (°C)', 'H (%)', 'EtOH_smooth', 'TVOC_smooth', 'IAQ_lag1']
features_den = ['T (°C)', 'H (%)', 'EtOH_smooth', 'TVOC_smooth']

dt_model = DecisionTreeClassifier(max_depth=3, random_state=42)
dt_model.fit(df_real[features_iaq], df_real['IAQ_target'])

rf_model = RandomForestClassifier(n_estimators=30, max_depth=5, class_weight='balanced', random_state=42)
rf_model.fit(df_real[features_den], df_real['Density_target'])

print("--- 2. ĐỌC DỮ LIỆU GIẢ LẬP VÀ TIỀN XỬ LÝ ---")
df_sim = pd.read_csv('ZMOD4410_test_data_500.csv')
# Phải làm mượt và tạo biến trễ cho dữ liệu test y hệt như dữ liệu train
df_sim['EtOH_smooth'] = df_sim['EtOH'].rolling(5).mean()
df_sim['TVOC_smooth'] = df_sim['TVOC'].rolling(5).mean()
df_sim['IAQ_lag1'] = df_sim['IAQ'].shift(1)
df_sim.dropna(inplace=True) # Bỏ 5 dòng đầu bị NaN do rolling

print("--- 3. DỰ ĐOÁN TRÊN 5 KỊCH BẢN GIẢ LẬP ---")
df_sim['Predicted_IAQ'] = dt_model.predict(df_sim[features_iaq])
df_sim['Predicted_Density'] = rf_model.predict(df_sim[features_den])

# --- 4. VẼ BIỂU ĐỒ ĐÁNH GIÁ ---
fig, axes = plt.subplots(3, 1, figsize=(14, 10), sharex=True)

# Plot 1: Tín hiệu Môi trường (eCO2 và TVOC)
axes[0].plot(df_sim['Row'], df_sim['eCO2'], color='gray', label='eCO2 (Thực tế)')
axes[0].set_ylabel('eCO2 (ppm)')
ax0_twin = axes[0].twinx()
ax0_twin.plot(df_sim['Row'], df_sim['TVOC_smooth'], color='purple', label='TVOC Smooth', alpha=0.6)
ax0_twin.set_ylabel('TVOC')
axes[0].set_title('Tín hiệu Môi trường qua 5 Kịch bản (Sạch -> Có người -> Hóa chất -> Mở cửa -> Phục hồi)')

# Plot 2: Dự đoán Mật độ người
axes[1].plot(df_sim['Row'], df_sim['Predicted_Density'], color='orange', drawstyle='steps-mid', linewidth=2)
axes[1].set_yticks([0, 1, 2])
axes[1].set_yticklabels(['0: Vắng', '1: Vừa', '2: Đông'])
axes[1].set_ylabel('Mật độ dự đoán')
axes[1].grid(True, axis='y')

# Plot 3: Dự đoán IAQ
axes[2].plot(df_sim['Row'], df_sim['Predicted_IAQ'], color='green', drawstyle='steps-mid', linewidth=2)
axes[2].set_yticks([1, 2, 3, 4, 5])
axes[2].set_ylabel('Mức IAQ (1-5)')
axes[2].set_xlabel('Mẫu thời gian (Row)')
axes[2].grid(True, axis='y')

# Thêm vạch phân chia các kịch bản
for ax in axes:
    for vline in [100, 250, 350, 420]:
        ax.axvline(x=vline, color='red', linestyle='--', alpha=0.5)

plt.tight_layout()
plt.savefig('simulation_test_results.png')
print("Đã lưu biểu đồ kết quả test vào 'simulation_test_results.png'. Hãy mở ra xem!")