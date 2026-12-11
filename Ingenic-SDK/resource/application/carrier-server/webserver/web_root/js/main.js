let ws = null;
let isLoading = false; // 新增：加载状态标记

// 页面加载完成后初始化
document.addEventListener('DOMContentLoaded', () => {
    // 初始化WebSocket
    initWebSocket();
    appendConfiguredApis();
    selectAPI(currentCategory, currentApi);
});

// Keep the navigation synchronized with config.js as modules grow.
function appendConfiguredApis() {
    normalizeConfiguredCategories();
    const nav = document.querySelector('.nav-panel');
    if (!nav || typeof apiConfigs === 'undefined') return;
    Object.keys(apiConfigs).forEach(category => {
        let section = nav.querySelector(`[data-api-category="${category}"]`);
        if (!section) {
            section = Array.from(nav.querySelectorAll('.nav-section')).find(el => {
                const heading = el.querySelector('h3');
                return heading && heading.textContent.trim() === category;
            });
            if (section) section.dataset.apiCategory = category;
        }
        if (!section) {
            section = document.createElement('div');
            section.className = 'nav-section';
            section.dataset.apiCategory = category;
            section.innerHTML = `<h3>${category}</h3><div class="api-list"></div>`;
            nav.appendChild(section);
        }
        const list = section.querySelector('.api-list') || section.querySelector('div');
        Object.keys(apiConfigs[category]).forEach(api => {
            let item = document.getElementById(`${category}_${api}`);
            if (!item) {
                item = document.createElement('div');
                item.className = 'api-item';
                item.id = `${category}_${api}`;
                list.appendChild(item);
            }
            item.textContent = api;
            item.onclick = () => selectAPI(category, api);
        });
    });
}

function normalizeConfiguredCategories() {
    if (typeof apiConfigs === 'undefined' || !apiConfigs.SYSTEM) return;
    const routes = {
        'IMP_FrameSource_': 'FRAME_SOURCE',
        'IMP_AI_': 'AUDIO',
        'IMP_AO_': 'AUDIO',
        'IMP_DMIC_': 'AUDIO'
    };
    Object.keys(apiConfigs.SYSTEM).forEach(api => {
        const prefix = Object.keys(routes).find(item => api.indexOf(item) === 0);
        if (!prefix) return;
        const category = routes[prefix];
        if (!apiConfigs[category]) apiConfigs[category] = {};
        apiConfigs[category][api] = apiConfigs.SYSTEM[api];
        delete apiConfigs.SYSTEM[api];
    });
}

// 初始化WebSocket
function initWebSocket() {
    // 动态获取当前页面的主机地址和端口
    const host = window.location.hostname;
    const port = 8000; // 保持与服务端端口一致

    // 创建动态 WebSocket 地址
    ws = new WebSocket(`ws://${host}:${port}/websocket`);

    ws.onopen = () => {
        console.log("WebSocket 连接成功");
        document.getElementById('status-dot').style.background = '#28a745';
        document.getElementById('status-text').textContent = '已连接';
    };
    // 修改WebSocket消息处理
    ws.onmessage = (event) => {
        try {
            const data = JSON.parse(event.data);
            console.log("WebSocket 收到消息:", data);
            // 新增请求ID匹配逻辑
            if (data.id && pendingRequests.has(data.id)) {
                const { resolve, reject } = pendingRequests.get(data.id);
                pendingRequests.delete(data.id);
                data.error ? reject(data.error) : resolve(data.result);
            }
            document.getElementById('response-content').textContent = JSON.stringify(data, null, 2);
        } catch (e) {
            console.error("消息处理失败:", e);
        }
    };
    ws.onerror = (error) => {
            console.error("WebSocket 错误:", error);
        document.getElementById('response-content').textContent = `错误: ${error.message || '连接错误'}`;
    };
    ws.onclose = () => {
        console.log("WebSocket 连接已关闭");
        document.getElementById('status-dot').style.background = '#dc3545';
        document.getElementById('status-text').textContent = '已断开';
    };
}
// 选择API
function selectAPI(category, api) {
    // 移除之前的选中样式
    document.querySelectorAll(`[id^="${currentCategory}_"]`).forEach(el => {
        el.style.background = '#f8f9fa';
        el.style.borderColor = 'rgba(0,0,0,0.05)';
        el.style.color = '#495057';
        el.style.fontWeight = 'normal';
    });
    
    // 设置新的选中样式
    const selectedEl = document.getElementById(`${category}_${api}`);
    if (selectedEl) {
        selectedEl.style.background = '#e3eefd';
        selectedEl.style.borderColor = 'rgba(44, 111, 187, 0.3)';
        selectedEl.style.color = '#2c6fbb';
        selectedEl.style.fontWeight = '500';
    }
    
    // 更新当前选中的API
    currentCategory = category;
    currentApi = api;
    
    // 更新表单
    updateForm();

    // Only auto-fetch for APIs that explicitly expose a GET operation.
    const config = apiConfigs[currentCategory][currentApi];
    if (config && Array.isArray(config.buttons) && config.buttons.includes("GET")) {
        autoFetchApiData();
    }
}
// 自动获取API数据
async function autoFetchApiData() {
    // 检查WebSocket连接状态
    if (!ws || ws.readyState !== 1) {
        showError("WebSocket连接未就绪");
        return;
    }
    
    // 检查是否正在加载中
    if (isLoading) {
        return;
    }
    
    try {
        // 设置加载状态
        isLoading = true;
        showLoadingIndicator();
        
        // 调用GET接口
        await callApi("GET");
        
        // 成功后显示提示
        showSuccessMessage("数据加载成功");
    } catch (error) {
        // 处理错误
        showError(error.message || "获取数据失败");
    } finally {
        // 重置加载状态
        isLoading = false;
        hideLoadingIndicator();
    }
}

// 显示加载指示器
function showLoadingIndicator() {
    const formContainer = document.getElementById('form-container');
    const loadingDiv = document.createElement('div');
    loadingDiv.id = 'loading-indicator';
    loadingDiv.style.position = 'absolute';
    loadingDiv.style.top = '0';
    loadingDiv.style.left = '0';
    loadingDiv.style.width = '100%';
    loadingDiv.style.height = '100%';
    loadingDiv.style.backgroundColor = 'rgba(255, 255, 255, 0.8)';
    loadingDiv.style.display = 'flex';
    loadingDiv.style.justifyContent = 'center';
    loadingDiv.style.alignItems = 'center';
    loadingDiv.style.zIndex = '10';
    
    const spinner = document.createElement('div');
    spinner.style.width = '40px';
    spinner.style.height = '40px';
    spinner.style.border = '3px solid #f3f3f3';
    spinner.style.borderTop = '3px solid #2c6fbb';
    spinner.style.borderRadius = '50%';
    spinner.style.animation = 'spin 1s linear infinite';
    
    const text = document.createElement('div');
    text.style.marginLeft = '15px';
    text.textContent = '加载中...';
    
    loadingDiv.appendChild(spinner);
    loadingDiv.appendChild(text);
    formContainer.appendChild(loadingDiv);
    
    // 添加旋转动画
    const style = document.createElement('style');
    style.textContent = `
        @keyframes spin {
            0% { transform: rotate(0deg); }
            100% { transform: rotate(360deg); }
        }
    `;
    document.head.appendChild(style);
}

// 隐藏加载指示器
function hideLoadingIndicator() {
    const loadingIndicator = document.getElementById('loading-indicator');
    if (loadingIndicator) {
        loadingIndicator.remove();
    }
}

// 显示成功消息
function showSuccessMessage(message) {
    const responseContent = document.getElementById('response-content');
    const timestamp = new Date().toLocaleTimeString();
    responseContent.textContent = `✅ [${timestamp}] ${message}\n\n${responseContent.textContent}`;
}

function addParam (param, container) {
    const formGroup = document.createElement('div');
    formGroup.style.marginBottom = '5px';
    formGroup.style.display = 'flex'; // 新增flex布局
    formGroup.style.alignItems = 'center'; // 垂直居中
    formGroup.style.gap = '10px'; // 元素间距

    const label = document.createElement('label');
    let rangeText = '';
    if (param.allowed) rangeText = ` [${param.allowed.join(', ')}]`;
    else if (param.type === 'number' && param.min !== undefined && param.max !== undefined) rangeText = ` [${param.min}-${param.max}]`;
    else if (param.type === 'number' && param.min !== undefined) rangeText = ` [>=${param.min}]`;
    else if (param.type === 'checkbox') rangeText = ' [0/1]';
    label.textContent = param.name + rangeText;
    label.style.minWidth = '180px'; // 新增标签固定宽度
    label.style.display = 'block';
    label.style.marginBottom = '4px';
    label.style.color = '#495057';
    label.style.fontSize = '0.8rem';
    let input;
    if (param.type === 'select') {
        input = document.createElement('select');
        input.id = param.id;
        input.style.width = '100%';
        input.style.padding = '4px';
        input.style.background = 'white';
        input.style.border = '1px solid rgba(0,0,0,0.1)';
        input.style.borderRadius = '4px';
        input.style.color = '#495057';
        input.style.flex = '1'; // 输入框自动填充剩余空间
        param.options.forEach(option => {
            const opt = document.createElement('option');
            opt.value = option;
            opt.textContent = option;
            if (param.value === option) opt.selected = true;
            input.appendChild(opt);
        });
        formGroup.appendChild(label);
        formGroup.appendChild(input);
        container.appendChild(formGroup);
        if (param.branches) {
            input.addEventListener('change', () => {
                // 清除旧的动态参数
                const existingParams = container.querySelectorAll(`[data-parent="${param.id}"]`);
                existingParams.forEach(el => el.remove());
                // 加载新的分支参数
                if (param.branches && param.branches[input.value]) {
                    const branchContainer = document.createElement('div');
                    branchContainer.dataset.parent = param.id; // 标记父级参数
                    param.branches[input.value].forEach(p => {
                        addParam(p, branchContainer);
                    });
                    container.appendChild(branchContainer);
                }
            });
            // 初始加载分支参数
            if (param.branches && param.branches[param.value]) {
                const branchContainer = document.createElement('div');
                branchContainer.dataset.parent = param.id;
                param.branches[param.value].forEach(p => {
                    addParam(p, branchContainer);
                });
                container.appendChild(branchContainer);
            }
        }
    } else if (param.type === 'checkbox') {
        input = document.createElement('input');
        input.type = param.type;
        input.id = param.id;
        input.name = param.name;
        input.value = param.value;
        input.checked = param.checked;
        if (param.id === 'flicker_mode' || param.id === 'flicker_freq')
        input.className = '.water-wave-input'; // 添加特定类名用于标识

        // 创建描述文本
        const descSpan = document.createElement('span');
        descSpan.textContent = param.desc;
        descSpan.style.color = '#6c757d';
        descSpan.style.fontSize = '0.8rem';
        descSpan.style.marginLeft = '8px';

        // 创建提示图标
        const tooltipIcon = document.createElement('i');
        tooltipIcon.className = 'fa fa-info-circle';
        tooltipIcon.style.color = '#999';
        tooltipIcon.style.marginLeft = '5px';
        tooltipIcon.title = param.desc;

        // 创建容器包裹checkbox和描述
        const checkboxContainer = document.createElement('div');
        checkboxContainer.style.display = 'flex';
        checkboxContainer.style.alignItems = 'center';

        checkboxContainer.appendChild(input);
        checkboxContainer.appendChild(descSpan);
        checkboxContainer.appendChild(tooltipIcon);

        // 关联label和checkbox
        label.htmlFor = param.id;

        formGroup.appendChild(label);
        formGroup.appendChild(checkboxContainer);
        container.appendChild(formGroup);

        // 添加状态变化监听
        input.addEventListener('change', function() {
        toggleWaterWaveInputs(this.checked);
        });

        // 初始化输入框状态
        toggleWaterWaveInputs(input.checked);
        
    }else if (param.type === 'static') {
        // 新增静态文本框类型
        const staticText = document.createElement('div');
        staticText.id = param.id;
        staticText.textContent = param.desc ;
        staticText.style.width = '100%';
        staticText.style.padding = '4px';
        staticText.style.background = '#f8f9fa';
        staticText.style.border = '1px solid rgba(0,0,0,0.05)';
        staticText.style.borderRadius = '4px';
        staticText.style.color = '#6c757d';
        staticText.style.fontSize = '0.85rem';
        staticText.style.flex = '1';
        staticText.style.cursor = 'default';
        
        formGroup.appendChild(label);
        formGroup.appendChild(staticText);
        
        // 添加工具提示（可选）
        if (param.desc) {
            const tooltip = document.createElement('span');
            tooltip.className = 'tooltip';
            tooltip.innerHTML = '<i class="fa fa-info-circle"></i>';
            tooltip.title = param.desc;
            formGroup.appendChild(tooltip);
        }
        
        container.appendChild(formGroup);
    } else if (param.type === 'textarea') {
    // 新增多行文本框类型
    input = document.createElement('textarea');
    input.id = param.id;
    input.value = param.value;
    input.style.width = '100%';
    input.style.maxWidth = '800px'; // 限制最大宽度为800像素
    input.style.padding = '6px';
    input.style.background = 'white';
    input.style.border = '1px solid rgba(0,0,0,0.1)';
    input.style.borderRadius = '4px';
    input.style.color = '#495057';
    input.style.flex = '1';
    input.style.minHeight = param.rows ? (param.rows * 18) + 'px' : '80px'; // 基于行数计算高度
    input.style.resize = param.resize || 'vertical'; // 默认允许垂直调整大小
    input.style.wordWrap = 'break-word';        // HTML5属性，允许长单词换行
    input.style.overflowWrap = 'break-word';    // 兼容旧版浏览器
    input.style.whiteSpace = 'pre-wrap';        // 保留空白并允许换行
    
    // 可选参数：行数、最大长度、自动调整高度等
    if (param.rows) input.rows = param.rows;
    if (param.maxLength) input.maxLength = param.maxLength;
    
    formGroup.appendChild(label);
    formGroup.appendChild(input);
    
    if (param.desc) {
        const tooltip = document.createElement('span');
        tooltip.className = 'tooltip';
        tooltip.innerHTML = '<i class="fa fa-info-circle"></i>';
        tooltip.title = param.desc;
        formGroup.appendChild(tooltip);
    }
    
    container.appendChild(formGroup);
    }
    else {
        input = document.createElement('input');
        input.type = param.type;
        input.id = param.id;
        input.value = param.value;
        input.style.width = '100%';
        input.style.padding = '4px';
        input.style.background = 'white';
        input.style.border = '1px solid rgba(0,0,0,0.1)';
        input.style.borderRadius = '4px';
        input.style.color = '#495057';
        input.style.flex = '1'; // 输入框自动填充剩余空间
        if (param.min !== undefined) input.min = param.min;
        if (param.max !== undefined) input.max = param.max;

        const tooltip = document.createElement('span');
        tooltip.className = 'tooltip';
        tooltip.innerHTML =  param.desc  + '</span>';
 
        formGroup.appendChild(label);
        formGroup.appendChild(input);
        if(param.desc)
        formGroup.appendChild(tooltip);
        container.appendChild(formGroup);
    }
}

function toggleWaterWaveInputs(enabled) {
    const waterWaveInputs = document.querySelectorAll('.water-wave-input');
    
    waterWaveInputs.forEach(input => {
        if (enabled) {
            // 启用输入框
            input.disabled = false;
            input.style.opacity = '1';
            input.style.backgroundColor = 'white';
            input.style.cursor = 'text';
            // 移除禁用样式
            if (input.nextElementSibling && input.nextElementSibling.classList.contains('disabled-overlay')) {
                input.nextElementSibling.remove();
            }
        } else {
            // 禁用输入框
            input.disabled = true;
            input.style.opacity = '0.5';
            input.style.backgroundColor = '#f8f9fa';
            input.style.cursor = 'not-allowed';
            
            // 添加禁用覆盖层（可选，提供更明显的视觉效果）
            if (!input.nextElementSibling || !input.nextElementSibling.classList.contains('disabled-overlay')) {
                const overlay = document.createElement('div');
                overlay.className = 'disabled-overlay';
                overlay.style.position = 'absolute';
                overlay.style.top = '0';
                overlay.style.left = '0';
                overlay.style.width = '100%';
                overlay.style.height = '100%';
                overlay.style.zIndex = '1';
                
                const parent = input.parentElement;
                parent.style.position = 'relative';
                parent.appendChild(overlay);
            }
        }
    });
}

// 更新表单
function updateForm() {
    const config = apiConfigs[currentCategory][currentApi];
    // 更新标题和描述
    document.getElementById('api-title').innerHTML = config.title;
    document.getElementById('api-desc').innerHTML = config.desc;
    // 清空表单容器
    const formContainer = document.getElementById('form-container');
    formContainer.innerHTML = '';
    config.buttons.forEach(b => {
        const button = document.createElement('button');
        button.textContent = b;
        button.onclick = () => callApi(b); // 传递按钮类型参数
        // 基础样式
        button.style.background = '#2c6fbb';
        button.style.color = 'white';
        button.style.border = 'none';
        button.style.marginBottom = '20px';
        button.style.marginRight = '20px';
        button.style.padding = '10px 20px';
        // 新增交互效果
        button.style.boxShadow = '0 2px 4px rgba(0,0,0,0.1)';
        button.style.transition = 'all 0.15s ease';
        // 按钮按下效果
        button.onmousedown = () => {
            button.style.background = '#1e4a7e';
            button.style.boxShadow = '0 1px 2px rgba(0,0,0,0.1)';
            button.style.transform = 'translateY(1px)';
        };
        // 恢复默认状态
        button.onmouseup =
        button.onmouseleave = () => {
            button.style.background = '#2c6fbb';
            button.style.boxShadow = '0 2px 4px rgba(0,0,0,0.1)';
            button.style.transform = 'translateY(0)';
        };
        // 保持原有其他样式
        button.style.borderRadius = '4px';
        button.style.cursor = 'pointer';
        button.style.fontSize = '0.95rem';
        button.style.transition = 'all 0.2s';
        formContainer.appendChild(button);
    });
    // 创建新的表单元素
    config.params.forEach(param => {
        addParam(param, formContainer);
    });
}
async function callApi(operation) {
    if (!ws || ws.readyState !== 1) {
        showError("WebSocket连接未就绪");
        return;
    }
    const requestId = Date.now();
    const requestData = {
        id: requestId,
        method: currentApi,
        params: {
            op: operation,
            attrs: getFormData()
        }
    };
    try {
        const response = await Promise.race([
            new Promise((resolve, reject) => {
                pendingRequests.set(requestId, { resolve, reject });
                ws.send(JSON.stringify(requestData));
            }),
            new Promise((_, reject) =>
                setTimeout(() => reject(new Error("请求超时")), REQUEST_TIMEOUT)
            )
        ]);
        showSuccess(response);
        if (operation === "GET") {
            updateFormData(response.attrs);
        }
    } catch (error) {
        const detail = error && error.message && typeof error.message === 'object'
            ? JSON.stringify(error.message, null, 2)
            : (error && error.message ? error.message : JSON.stringify(error));
        showError(detail);
        pendingRequests.delete(requestId);
    }
}

function getFormData() {
    const attrs = {};
    document.querySelectorAll('#form-container input, #form-container select, #form-container textarea').forEach(el => {
        let value;
        
        // 统一处理不同类型控件
        if (el.type === 'checkbox') {
            value = el.checked ? 1 : 0;
            console.log(`控111aa件 ${el.id} 的值: ${value} ${el.name} ${el.value} `);
        } else if (el.type === 'number' || el.type === 'range') {
            value = parseFloat(el.value) || 0;
        } else if (el.tagName === 'TEXTAREA') {
            // 专门处理textarea，支持默认值
            value = el.value || '';
        } else {
            // 处理文本输入和选择框
            value = el.value || '';
        }
        
        // 统一去除首尾空格（可选）
        if (typeof value === 'string') {
            value = value.trim();
        }
        
        attrs[el.id] = value;
        console.log(`控件 ${el.id} 的值: ${value}`);
    });
    return attrs;
}
function updateFormData(data) {
    const config = apiConfigs[currentCategory][currentApi];
    if (currentApi === "IMP_Encoder_GetChnAttrRcMode") {
        const rcMode = data.enctype_rcmode;
        const rcModeSelect = document.getElementById("enctype_rcmode");
        if (rcModeSelect) {
            rcModeSelect.value = rcMode;
            rcModeSelect.dispatchEvent(new Event("change"));
        }
    }
    console.log("update form data:", data);
    
    // 选择所有表单元素，包括textarea
    const formElements = document.querySelectorAll('#form-container input, #form-container select, #form-container textarea');
    
    formElements.forEach(element => {
        if (data[element.id] !== undefined) {
            console.log("update:", element.id, data[element.id]);
            
            if (element.type === 'checkbox') {
                element.checked = data[element.id] === 1;
            } 
            else if (element.tagName === 'TEXTAREA') {
                // 专门处理textarea元素
                element.value = data[element.id] || '';
            }
            else {
                element.value = data[element.id];
            }
        } else {
            console.log("warn: data for update form not found", element.id);
        }
    });
}
function showSuccess(data) {
    const container = document.getElementById('response-content');
    const timestamp = new Date().toLocaleTimeString();
    container.textContent = `✅ [${timestamp}] 成功:\n${JSON.stringify(data, null, 2)}\n\n${container.textContent}`;
}
function showError(msg) {
    const container = document.getElementById('response-content');
    const timestamp = new Date().toLocaleTimeString();
    container.textContent = `❌ [${timestamp}] 错误: ${msg}\n\n${container.textContent}`;
    document.getElementById('status-dot').style.background = '#dc3545';
    setTimeout(() => {
        document.getElementById('status-dot').style.background = '#28a745';
    }, 1000);
}
