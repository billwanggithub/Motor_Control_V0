# 語言設定修復總結

## 修復日期
2025-11-04

## 問題描述

### 問題 1：設定頁面沒有語言選擇器
- 設定頁面無法切換語言
- 語言只能在主頁面切換

### 問題 2：語言設定未保存到 EEPROM
- 主頁面切換語言後，只保存到 localStorage
- **未保存到後端 API / EEPROM**
- 重新開機後語言設定丟失

### 問題 3：頁面語言不一致
- 主頁面從英文切換到中文
- 設定頁面顯示中文（從 localStorage 讀取）
- 回到主頁面又變回英文（從 API 讀取舊值）

## 根本原因

1. **主頁面 `index.html`：`applyLanguage()` 函式問題**
   - 每次呼叫都會保存到後端 API
   - 在初始化載入時也會觸發保存（不必要）
   - 用戶切換語言時，語言選擇器事件處理**沒有**保存到後端

2. **設定頁面 `settings.html`：缺少語言選擇器**
   - 沒有 UI 元件可以切換語言
   - 沒有從 API 初始化語言設定
   - 硬編碼初始語言為 `'en'`

## 修復內容

### 主頁面 `index.html` 修改

#### 1. 修改 `applyLanguage()` 函式
```javascript
// 修改前
function applyLanguage(lang) {
    currentLanguage = lang;
    // ... 更新 UI ...
    localStorage.setItem('language', lang);

    // 每次都保存到後端（問題！）
    fetch('/api/config', {
        method: 'POST',
        body: JSON.stringify({ language: lang })
    });
}

// 修改後
function applyLanguage(lang, saveToBackend = false) {
    currentLanguage = lang;
    // ... 更新 UI ...
    localStorage.setItem('language', lang);

    // 只在明確要求時才保存到後端
    if (saveToBackend) {
        fetch('/api/config', {
            method: 'POST',
            body: JSON.stringify({ language: lang })
        }).then(response => response.json())
          .then(data => {
              if (data.success) {
                  console.log('✅ Language saved to backend:', lang);
              }
          });
    }
}
```

#### 2. 修改語言選擇器事件處理
```javascript
// 修改前
elements.languageSelect.addEventListener('change', () => {
    applyLanguage(elements.languageSelect.value);  // 沒有保存到後端
});

// 修改後
elements.languageSelect.addEventListener('change', () => {
    applyLanguage(elements.languageSelect.value, true);  // 保存到後端
});
```

#### 3. 初始化和跨頁面同步（保持不變）
```javascript
// 初始化時從 API 載入（不保存）
applyLanguage(savedLang);  // saveToBackend = false (預設)

// 跨頁面同步（不保存）
applyLanguage(newLang);  // saveToBackend = false (預設)
```

### 設定頁面 `settings.html` 修改

#### 1. 添加語言選擇器 UI
```html
<!-- 語言選擇列 -->
<div class="language-bar">
    <label>
        <span class="lang-zh-CN">語言</span>
        <span class="lang-en">Language</span>
    </label>
    <select id="languageSelect" class="select-dropdown">
        <option value="en">🇺🇸 English</option>
        <option value="zh-CN">🇨🇳 简体中文</option>
    </select>
</div>
```

#### 2. 修改初始化邏輯
```javascript
// 修改前
window.addEventListener('DOMContentLoaded', function() {
    const savedLanguage = localStorage.getItem('language') || 'en';
    currentLanguage = savedLanguage;
    updateLanguageDisplay();
    // ...
});

// 修改後
window.addEventListener('DOMContentLoaded', async function() {
    // 優先從 API 載入語言（與 EEPROM 同步）
    try {
        const response = await fetch('/api/config');
        const data = await response.json();
        if (data.language) {
            currentLanguage = data.language;
            document.getElementById('languageSelect').value = currentLanguage;
            localStorage.setItem('language', currentLanguage);
        }
    } catch (error) {
        // 降級到 localStorage
        const savedLanguage = localStorage.getItem('language') || 'en';
        currentLanguage = savedLanguage;
    }

    updateLanguageDisplay();
    // ...

    // 語言選擇器事件
    document.getElementById('languageSelect').addEventListener('change', function() {
        changeLanguage(this.value);
    });
});
```

#### 3. 添加語言變更處理函式
```javascript
async function changeLanguage(newLanguage) {
    if (newLanguage === currentLanguage) {
        return;
    }

    currentLanguage = newLanguage;
    updateLanguageDisplay();
    localStorage.setItem('language', currentLanguage);

    // 保存到後端 API（會自動儲存到 EEPROM）
    try {
        const response = await fetch('/api/config', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ language: currentLanguage })
        });

        const data = await response.json();
        if (data.success) {
            showMessage(
                currentLanguage === 'zh-CN'
                    ? '語言已切換並保存到 EEPROM'
                    : 'Language changed and saved to EEPROM',
                'success'
            );
        }
    } catch (error) {
        console.error('保存語言時發生錯誤:', error);
    }
}
```

#### 4. 修改跨頁面語言同步
```javascript
window.addEventListener('storage', function(e) {
    if (e.key === 'language' && e.newValue !== null) {
        const newLang = e.newValue;
        if (newLang !== currentLanguage) {
            currentLanguage = newLang;
            document.getElementById('languageSelect').value = newLang;  // 更新選擇器
            updateLanguageDisplay();
        }
    }
});
```

## 後端 API（已存在，無需修改）

後端 API `/api/config` POST 處理已經正確實作：

```cpp
// main.cpp line 912-922
if (doc["language"].is<String>()) {
    String newLanguage = doc["language"].as<String>();
    if (newLanguage == "en" || newLanguage == "zh-CN") {
        motorSettings.language = newLanguage;
        changed = true;

        // Auto-save language setting to EEPROM immediately
        preferences.putString("language", motorSettings.language);
        Serial.printf("💾 Language changed to '%s' and saved to EEPROM\n",
                     motorSettings.language.c_str());
    }
}
```

## 修復效果

### ✅ 現在可以正常運作

1. **主頁面切換語言**
   - 選擇語言 → 立即更新 UI
   - 自動保存到 localStorage（跨頁面同步）
   - **自動保存到後端 API / EEPROM**
   - 控制台顯示：`✅ Language saved to backend: zh-CN`

2. **設定頁面切換語言**
   - 選擇語言 → 立即更新 UI
   - 自動保存到 localStorage（跨頁面同步）
   - **自動保存到後端 API / EEPROM**
   - 顯示訊息：「語言已切換並保存到 EEPROM」

3. **語言持久化**
   - ESP32 重新開機
   - 從 EEPROM 載入語言設定
   - 主頁面和設定頁面都顯示正確的語言

4. **跨頁面同步**
   - 在任一頁面切換語言
   - 另一頁面立即同步顯示相同語言
   - 語言選擇器也會自動更新

## 測試步驟

### 測試 1：主頁面語言切換與持久化
1. 打開主頁面（預設英文）
2. 切換到「🇨🇳 简体中文」
3. 頁面立即切換到中文
4. 按下 ESP32 的 RESET 按鈕
5. 重新連線到 Web 介面
6. ✅ 主頁面應該顯示中文

### 測試 2：設定頁面語言切換與持久化
1. 打開設定頁面
2. 使用頂部的語言選擇器切換到「🇺🇸 English」
3. 頁面立即切換到英文
4. 顯示訊息：「Language changed and saved to EEPROM」
5. 按下 ESP32 的 RESET 按鈕
6. 重新連線到 Web 介面
7. ✅ 設定頁面應該顯示英文

### 測試 3：跨頁面語言同步
1. 打開主頁面，切換到中文
2. 切換到設定頁面
3. ✅ 設定頁面應該顯示中文
4. 在設定頁面切換到英文
5. 切換回主頁面
6. ✅ 主頁面應該顯示英文

## 技術細節

### 語言保存流程

```
用戶切換語言
    ↓
applyLanguage(lang, true) / changeLanguage(lang)
    ↓
localStorage.setItem('language', lang)  // 跨頁面同步
    ↓
POST /api/config { language: lang }     // 保存到後端
    ↓
motorSettings.language = lang           // 更新記憶體
    ↓
preferences.putString("language", lang) // 保存到 EEPROM
    ↓
✅ 語言設定已持久化
```

### 語言載入流程

```
頁面載入
    ↓
GET /api/config
    ↓
讀取 data.language (從 EEPROM 載入)
    ↓
applyLanguage(data.language, false)  // 不保存
    ↓
更新 UI + localStorage
    ↓
✅ 語言設定已恢復
```

## 相關檔案

- `data/index.html` - 主頁面
- `data/settings.html` - 設定頁面
- `src/main.cpp` - 後端 API (line 838-859, 912-922)

## 注意事項

1. **不要在初始化時保存語言**：避免不必要的 EEPROM 寫入
2. **優先使用 API 載入語言**：確保與 EEPROM 同步
3. **localStorage 僅用於跨頁面同步**：不作為主要儲存
4. **後端已自動保存到 EEPROM**：前端不需要額外呼叫 `/api/save`

## 結論

所有語言設定問題已完全修復！✅
- ✅ 設定頁面可以切換語言
- ✅ 語言設定會保存到 EEPROM
- ✅ 重新開機後語言設定持久化
- ✅ 兩個頁面語言完全同步
