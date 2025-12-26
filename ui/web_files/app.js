// Aquaponics Control System - Web Interface

const API_BASE = '/api';
const UPDATE_INTERVAL = 2000; // 2 seconds

let updateTimer = null;

// Update connection status
function updateConnectionStatus(connected) {
    const statusEl = document.getElementById('connection-status');
    if (connected) {
        statusEl.textContent = 'Online';
        statusEl.className = 'status-badge online';
    } else {
        statusEl.textContent = 'Offline';
        statusEl.className = 'status-badge offline';
    }
}

// Format time
function formatUptime(seconds) {
    const days = Math.floor(seconds / 86400);
    const hours = Math.floor((seconds % 86400) / 3600);
    const mins = Math.floor((seconds % 3600) / 60);
    const secs = seconds % 60;
    
    if (days > 0) {
        return `${days}d ${hours}h ${mins}m`;
    } else if (hours > 0) {
        return `${hours}h ${mins}m ${secs}s`;
    } else if (mins > 0) {
        return `${mins}m ${secs}s`;
    } else {
        return `${secs}s`;
    }
}

// Update sensor display
function updateSensors(data) {
    if (!data.sensors) return;

    const sensors = data.sensors;
    
    document.getElementById('water-temp').textContent = 
        sensors.water_temp !== undefined ? sensors.water_temp.toFixed(1) : '--';
    document.getElementById('ph-value').textContent = 
        sensors.ph !== undefined ? sensors.ph.toFixed(2) : '--';
    document.getElementById('tds-value').textContent = 
        sensors.tds !== undefined ? sensors.tds.toFixed(0) : '--';
    document.getElementById('turbidity-value').textContent = 
        sensors.turbidity !== undefined ? sensors.turbidity.toFixed(1) : '--';
    document.getElementById('do-value').textContent = 
        sensors.do_mg_l !== undefined ? sensors.do_mg_l.toFixed(2) : '--';
    document.getElementById('ec-value').textContent = 
        sensors.ec !== undefined ? sensors.ec.toFixed(0) : '--';
    document.getElementById('water-level').textContent = 
        sensors.water_level !== undefined ? sensors.water_level.toFixed(1) : '--';
    document.getElementById('air-temp').textContent = 
        sensors.air_temp !== undefined ? sensors.air_temp.toFixed(1) : '--';
    document.getElementById('air-humidity').textContent = 
        sensors.air_humidity !== undefined ? sensors.air_humidity.toFixed(1) : '--';

    // Update sensor status
    const sensorStatusEl = document.getElementById('sensor-status');
    sensorStatusEl.textContent = sensors.valid ? 'Valid' : 'Invalid';
    sensorStatusEl.className = sensors.valid ? 'info-value valid' : 'info-value invalid';
}

// Update actuator display
function updateActuators(data) {
    if (!data.actuators) return;

    const actuators = data.actuators;
    
    updateActuatorStatus('pump', actuators.pump);
    updateActuatorStatus('air', actuators.air_pump);
    updateActuatorStatus('light', actuators.light);
    updateActuatorStatus('heater', actuators.heater);
}

function updateActuatorStatus(name, state) {
    const statusEl = document.getElementById(`${name}-status`);
    const btnEl = document.getElementById(`${name}-btn`);
    
    if (statusEl) {
        statusEl.textContent = state ? 'ON' : 'OFF';
        statusEl.className = state ? 'actuator-status on' : 'actuator-status off';
    }
    
    if (btnEl) {
        btnEl.textContent = state ? 'Turn OFF' : 'Turn ON';
        btnEl.className = state ? 'control-btn active' : 'control-btn';
    }
}

// Update system status
function updateSystemStatus(data) {
    if (data.uptime !== undefined) {
        document.getElementById('uptime').textContent = formatUptime(data.uptime);
    }
    
    const failsafeEl = document.getElementById('failsafe-status');
    if (data.failsafe !== undefined) {
        failsafeEl.textContent = data.failsafe ? 'Active' : 'Inactive';
        failsafeEl.className = data.failsafe ? 'info-value warning' : 'info-value';
    }
}

// Fetch system state
async function fetchSystemState() {
    try {
        const response = await fetch(`${API_BASE}/state`);
        if (!response.ok) {
            throw new Error('Network response was not ok');
        }
        
        const data = await response.json();
        updateConnectionStatus(true);
        updateSensors(data);
        updateActuators(data);
        updateSystemStatus(data);
    } catch (error) {
        console.error('Error fetching system state:', error);
        updateConnectionStatus(false);
    }
}

// Toggle relay
async function toggleRelay(relayName) {
    try {
        // Get current state
        const response = await fetch(`${API_BASE}/state`);
        const data = await response.json();
        
        let currentState = false;
        if (relayName === 'pump') currentState = data.actuators.pump;
        else if (relayName === 'air') currentState = data.actuators.air_pump;
        else if (relayName === 'light') currentState = data.actuators.light;
        else if (relayName === 'heater') currentState = data.actuators.heater;
        
        const newState = !currentState;
        
        // Send control command
        const controlResponse = await fetch(`${API_BASE}/control`, {
            method: 'POST',
            headers: {
                'Content-Type': 'application/x-www-form-urlencoded',
            },
            body: `relay=${relayName}&state=${newState ? 'on' : 'off'}`
        });
        
        if (controlResponse.ok) {
            // Update immediately
            setTimeout(fetchSystemState, 100);
        }
    } catch (error) {
        console.error('Error toggling relay:', error);
        alert('Failed to control relay');
    }
}

// Start auto-update
function startAutoUpdate() {
    fetchSystemState(); // Initial fetch
    updateTimer = setInterval(fetchSystemState, UPDATE_INTERVAL);
}

// Stop auto-update
function stopAutoUpdate() {
    if (updateTimer) {
        clearInterval(updateTimer);
        updateTimer = null;
    }
}

// Initialize on page load
window.addEventListener('load', () => {
    startAutoUpdate();
});

// Cleanup on page unload
window.addEventListener('beforeunload', () => {
    stopAutoUpdate();
});

