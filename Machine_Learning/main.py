import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import seaborn as sns

from sklearn.tree import DecisionTreeClassifier, export_text
from sklearn.ensemble import RandomForestClassifier
from sklearn.model_selection import train_test_split
from sklearn.metrics import accuracy_score, f1_score, confusion_matrix, classification_report

# Thử import SMOTE để xử lý mất cân bằng, nếu chưa có thì báo lỗi nhắc cài đặt
try:
    from imblearn.over_sampling import SMOTE
except ImportError:
    print("Vui lòng chạy lệnh: pip install imbalanced-learn để cài thư viện SMOTE")

# Để xuất code C
try:
    import m2cgen as m2c
except ImportError:
    print("Vui lòng chạy lệnh: pip install m2cgen để xuất code C")

print("="*60)
print("BẮT ĐẦU QUÁ TRÌNH TIỀN XỬ LÝ DỮ LIỆU CHUNG")
print("="*60)

# ==========================================
# 1. TIỀN XỬ LÝ (CHUNG CHO CẢ 2 BÀI TOÁN)
# ==========================================
file_path = r'C:\Users\ADMIN\OneDrive\Desktop\BTL_IOT\Machine_learning\data1.xlsx'
df = pd.read_excel(file_path)

# Làm mượt
window_size = 5
df['EtOH_smooth'] = df['EtOH'].rolling(window=window_size).mean()
df['TVOC_smooth'] = df['TVOC'].rolling(window=window_size).mean()

# Feature cho IAQ
df['IAQ_lag1'] = df['IAQ'].shift(1)
df['IAQ_target'] = df['IAQ'].shift(-20)

# Nhãn IAQ
def get_uba_level(iaq):
    if pd.isna(iaq): return np.nan
    elif iaq <= 1.9: return 1
    elif iaq <= 2.9: return 2
    elif iaq <= 3.9: return 3
    elif iaq <= 4.9: return 4
    else: return 5

df['IAQ_target'] = df['IAQ_target'].apply(get_uba_level)

# Nhãn Mật độ người
def get_density_label(eco2):
    if pd.isna(eco2): return np.nan
    if eco2 <= 600: return 0
    elif eco2 <= 1000: return 1
    else: return 2

df['Density_target'] = df['eCO2'].apply(get_density_label)

# Làm sạch N/A
df_clean = df.dropna().copy()
df_clean['IAQ_target'] = df_clean['IAQ_target'].astype(int)
df_clean['Density_target'] = df_clean['Density_target'].astype(int)

print(f"Tổng số mẫu sau khi làm sạch: {len(df_clean)}")


print("\n" + "="*60)
print("PIPELINE 1: DỰ ĐOÁN IAQ TƯƠNG LAI (DECISION TREE)")
print("="*60)

# ==========================================
# 2. BÀI TOÁN IAQ: HOLD-OUT & DECISION TREE
# ==========================================
n = len(df_clean)
train_end = int(n * 0.7)
val_end = int(n * 0.8)

train_df = df_clean.iloc[:train_end]
val_df = df_clean.iloc[train_end:val_end]
test_df = df_clean.iloc[val_end:]

features_iaq = ['T (°C)', 'H (%)', 'EtOH_smooth', 'TVOC_smooth', 'IAQ_lag1']
X_train_iaq = train_df[features_iaq]
y_train_iaq = train_df['IAQ_target']
X_val_iaq = val_df[features_iaq]
y_val_iaq = val_df['IAQ_target']
X_test_iaq = test_df[features_iaq]
y_test_iaq = test_df['IAQ_target']

print("Đang tìm kiếm độ sâu tối ưu cho IAQ...")
depths = range(2, 10)
results = []
best_val_f1 = -1
best_depth = 2
best_dt_model = None

for depth in depths:
    model = DecisionTreeClassifier(max_depth=depth, random_state=42)
    model.fit(X_train_iaq, y_train_iaq)
    
    y_train_pred = model.predict(X_train_iaq)
    train_acc = accuracy_score(y_train_iaq, y_train_pred)
    train_f1 = f1_score(y_train_iaq, y_train_pred, average='weighted')
    
    y_val_pred = model.predict(X_val_iaq)
    val_acc = accuracy_score(y_val_iaq, y_val_pred)
    val_f1 = f1_score(y_val_iaq, y_val_pred, average='weighted')
    
    results.append({'Max Depth': depth, 'Val Acc': val_acc, 'Val F1': val_f1})
    
    if val_f1 > best_val_f1:
        best_val_f1 = val_f1
        best_depth = depth
        best_dt_model = model

print(f"=> ĐÃ CHỌN ĐƯỢC MAX_DEPTH TỐI ƯU LÀ: {best_depth} (Val F1: {best_val_f1:.4f})")

# Đánh giá Test IAQ
y_test_pred_iaq = best_dt_model.predict(X_test_iaq)
test_acc_iaq = accuracy_score(y_test_iaq, y_test_pred_iaq)
test_f1_iaq = f1_score(y_test_iaq, y_test_pred_iaq, average='weighted')
print(f"Test Accuracy (IAQ): {test_acc_iaq:.4f} | Test F1-Score: {test_f1_iaq:.4f}")

# Vẽ CM IAQ
plt.figure(figsize=(7, 5))
cm_iaq = confusion_matrix(y_test_iaq, y_test_pred_iaq)
classes_iaq = np.unique(np.concatenate((y_test_iaq, y_test_pred_iaq)))
sns.heatmap(cm_iaq, annot=True, fmt='d', cmap='Blues', xticklabels=classes_iaq, yticklabels=classes_iaq)
plt.title(f'Confusion Matrix - IAQ (Depth={best_depth})')
plt.xlabel('Dự đoán'); plt.ylabel('Thực tế')
plt.tight_layout()
plt.savefig('confusion_matrix_iaq.png')

# Xuất C code cho IAQ
try:
    c_code_iaq = m2c.export_to_c(best_dt_model)
    with open('predict_iaq.c', 'w') as f: f.write(c_code_iaq)
    print("-> Đã lưu mô hình IAQ vào 'predict_iaq.c' và 'confusion_matrix_iaq.png'")
except NameError: pass
