const API_BASE = window.location.origin + '/api';

let activeIntervals = [];

function safeSetInterval(callback, interval, name = 'unknown') {
    console.log(`⏱️ Starting interval: ${name}`);
    const id = setInterval(() => {
        try {
            callback();
        } catch (error) {
            console.error(`❌ Error in ${name}:`, error);
            clearInterval(id);
        }
    }, interval);
    
    activeIntervals.push({ id, name, startTime: Date.now() });
    return id;
}

function debugIntervals() {
    console.log('📊 Active Intervals:');
    activeIntervals.forEach(int => {
        console.log(`  - ${int.name}: running for ${Date.now() - int.startTime}ms`);
    });
}

function clearAllIntervals() {
    console.warn('⚠️ Clearing all intervals!');
    activeIntervals.forEach(int => clearInterval(int.id));
    activeIntervals = [];
}

setInterval(() => {
    if (activeIntervals.length > 10) {
        console.warn('⚠️ WARNING: Too many active intervals!', activeIntervals.length);
    }
}, 5000);


const API_KEY = 'medisync2024';

async function apiCall(endpoint, method = 'GET', data = null, timeout = 10000) {
    const options = {
        method: method,
        headers: {
            'Content-Type': 'application/json',
            'X-API-Key': API_KEY
        }
    };
    
    if (data && (method === 'POST' || method === 'PUT' || method === 'DELETE')) {
        options.body = JSON.stringify(data);
    }
    
    try {
        // Create abort controller for timeout
        const controller = new AbortController();
        const timeoutId = setTimeout(() => controller.abort(), timeout);
        options.signal = controller.signal;
        
        const response = await fetch(API_BASE + endpoint, options);
        clearTimeout(timeoutId);
        
        if (!response.ok) {
            const errorData = await response.json().catch(() => ({}));
            throw new Error(errorData.error || `HTTP ${response.status}: ${response.statusText}`);
        }
        return await response.json();
    } catch (error) {
        if (error.name === 'AbortError') {
            console.error('API call timeout:', endpoint);
            throw new Error(`Request timeout after ${timeout}ms - ESP32 may be offline`);
        }
        console.error('API call failed:', endpoint, error);
        throw error;
    }
}

let currentPage = 'startup';
let currentContainer = null;
let containers = {};
let pendingContainers = {};
let pageHistory = [];
let isDarkMode = false;
let medicationHistory = [];
let currentFilter = 'all';
let countdownInterval = null;
let reminderCheckInterval = null;
let isConfigured = false;
let currentReminder = null;
let emergencyContacts = [];
let refillData = {};
let notificationsEnabled = false;
let voiceEnabled = false;
let recognition = null;
let accessCode = generateAccessCode();
let cachedNextPill = null;
let lastPillCacheTime = 0;
let shownReminders = new Set();

let deferredPrompt = null;
const installButton = document.getElementById('installButton');

// Listen for the beforeinstallprompt event
window.addEventListener('beforeinstallprompt', (e) => {
    console.log('💾 PWA Install prompt available');
    e.preventDefault();
    deferredPrompt = e;
    
    // Show install button
    if (installButton) {
        installButton.classList.remove('hidden');
    }
});

// Handle install button click
if (installButton) {
    installButton.addEventListener('click', async () => {
        if (!deferredPrompt) {
            console.log('❌ No install prompt available');
            return;
        }
        
        // Show the install prompt
        deferredPrompt.prompt();
        
        // Wait for user response
        const { outcome } = await deferredPrompt.userChoice;
        console.log(`👤 User response: ${outcome}`);
        
        if (outcome === 'accepted') {
            console.log('✅ User accepted install');
        } else {
            console.log('❌ User dismissed install');
        }
        
        // Clear the prompt
        deferredPrompt = null;
        installButton.classList.add('hidden');
    });
}

// Listen for successful installation
window.addEventListener('appinstalled', () => {
    console.log('🎉 PWA installed successfully!');
    deferredPrompt = null;
    if (installButton) {
        installButton.classList.add('hidden');
    }
});

// Check if already installed
window.addEventListener('load', () => {
    if (window.matchMedia('(display-mode: standalone)').matches) {
        console.log('✅ Running as installed PWA');
        if (installButton) {
            installButton.classList.add('hidden');
        }
    }
});

let smsSettings = {
    phoneNumbers: [],
    selectedTemplate: 'default',
    customMessage: '',
    phoneFormat: 'philippines',
    timingOptions: {
        before: false,
        beforeMinutes: 15,
        exact: false,
    }
};

let patientName = '';

let isAuthenticated = false;
let systemPasscode = '';
let hasAgreedToTerms = false;

let audioContext = null;

function initAudioContext() {
    if (!audioContext) {
        audioContext = new (window.AudioContext || window.webkitAudioContext)();
        console.log('AudioContext created, state:', audioContext.state);
    }
    
    // Resume if suspended (mobile requirement)
    if (audioContext.state === 'suspended') {
        console.log('Resuming suspended AudioContext...');
        audioContext.resume();
    }
    
    return audioContext;
}

// Initialize on first user interaction (mobile requirement)
document.addEventListener('touchstart', function initAudio() {
    console.log('Touch detected, initializing audio...');
    initAudioContext();
}, { once: true });

document.addEventListener('click', function initAudio() {
    console.log('Click detected, initializing audio....');
    initAudioContext();
}, { once: true });

const medicines = [
    'Acetaminophen', 'Actos', 'Advair', 'Albuterol', 'Alendronate', 'Allopurinol', 'Alprazolam', 
    'Amiodarone', 'Amlodipine', 'Amoxicillin', 'Aspirin', 'Atenolol', 'Atorvastatin', 'Azithromycin',
    'Benazepril', 'Budesonide', 'Bupropion',
    'Carvedilol', 'Cephalexin', 'Cetirizine', 'Ciprofloxacin', 'Citalopram', 'Clonazepam', 'Clopidogrel', 'Cyclobenzaprine',
    'Diazepam', 'Diclofenac', 'Digoxin', 'Diltiazem', 'Doxycycline', 'Duloxetine',
    'Enalapril', 'Escitalopram', 'Esomeprazole',
    'Famotidine', 'Fenofibrate', 'Finasteride', 'Fluoxetine', 'Fluticasone', 'Furosemide',
    'Gabapentin', 'Gemfibrozil', 'Glimepiride', 'Glipizide', 'Glyburide',
    'Hydrochlorothiazide', 'Hydrocodone', 'Hydroxyzine',
    'Ibuprofen', 'Insulin Glargine', 'Insulin Lispro', 'Irbesartan',
    'Lamotrigine', 'Lansoprazole', 'Levothyroxine', 'Lisinopril', 'Loratadine', 'Lorazepam', 'Losartan', 'Lovastatin',
    'Meloxicam', 'Metformin', 'Methotrexate', 'Methylprednisolone', 'Metoprolol', 'Montelukast',
    'Naproxen', 'Nifedipine',
    'Olanzapine', 'Omeprazole', 'Ondansetron', 'Oxycodone',
    'Pantoprazole', 'Paroxetine', 'Potassium Chloride', 'Pravastatin', 'Prednisone', 'Pregabalin', 'Propranolol',
    'Quetiapine',
    'Ramipril', 'Ranitidine', 'Risperidone', 'Rosuvastatin',
    'Sertraline', 'Simvastatin', 'Spironolactone', 'Sucralfate',
    'Tamsulosin', 'Tizanidine', 'Tramadol', 'Trazodone',
    'Valsartan', 'Venlafaxine', 'Verapamil',
    'Warfarin',
    'Zolpidem'
];

let customMedicines = [];

const smsTemplates = {
    default: "Reminder: [PATIENT] needs to take [MEDICINE] ([QUANTITY] pill(s)) at [TIME]",
    simple: "[PATIENT] - Time to take [MEDICINE] at [TIME]",
    detailed: "Hello! This is a reminder that [PATIENT] needs to take [QUANTITY] pill(s) of [MEDICINE] at [TIME] from Container [CONTAINER]. Please ensure medication is taken on time."
};

async function loadDataFromAPI() {
    console.log('Loading data from API...');
    
    try {
        const containersData = await apiCall('/containers', 'GET');
        containers = containersData || {};
        isConfigured = Object.keys(containers).length > 0;
        console.log('Loaded containers:', Object.keys(containers).length);
        
        const historyData = await apiCall('/history', 'GET');
        medicationHistory = historyData.map(item => ({
            ...item,
            datetime: new Date(item.datetime)
        }));
        console.log('Loaded history:', medicationHistory.length);
        
        const refillDataResponse = await apiCall('/refill', 'GET');
        refillData = {};
        for (const [key, value] of Object.entries(refillDataResponse)) {
            refillData[key] = {
                ...value,
                lastRefill: new Date(value.lastRefill)
            };
        }
        console.log('Loaded refill data:', Object.keys(refillData).length);
        
        emergencyContacts = await apiCall('/contacts', 'GET');
        console.log('Loaded contacts:', emergencyContacts.length);
        
        const settingsData = await apiCall('/settings', 'GET');
        if (settingsData && Object.keys(settingsData).length > 0) {
            isDarkMode = settingsData.isDarkMode || false;
            accessCode = settingsData.accessCode || generateAccessCode();
            customMedicines = settingsData.customMedicines || [];
            notificationsEnabled = settingsData.notificationsEnabled || false;
            patientName = settingsData.patientName || '';
            systemPasscode = settingsData.systemPasscode || '';
            hasAgreedToTerms = settingsData.hasAgreedToTerms || false;
            if (settingsData.smsSettings) {
                smsSettings = settingsData.smsSettings;
            }
            
            document.body.setAttribute('data-theme', isDarkMode ? 'dark' : 'light');
            updateThemeButtons();
            
            if (patientName && document.getElementById('patientName')) {
                document.getElementById('patientName').value = patientName;
            }
        }
        
        console.log('All data loaded successfully');
        
    } catch (error) {
        console.error('Error loading data:', error);
        alert('Failed to load data from server. Please check connection.');
    }
}

async function saveContainers() {
  try {
    const containerEntries = Object.entries(containers);
    console.log(`Saving ${containerEntries.length} containers...`);
    
    if (containerEntries.length === 0) {
      console.log('No containers to save');
      return;
    }
    
    for (let i = 0; i < containerEntries.length; i++) {
      const [id, config] = containerEntries[i];
      
      console.log(`Saving container ${i + 1}/${containerEntries.length}: ${config.medicineName}...`);
      
      // Update UI with progress
      const summaryContent = document.getElementById('summaryContent');
      if (summaryContent) {
        summaryContent.innerHTML = `
          <div class="empty-state">
            <div class="empty-state-icon">⏳</div>
            <p>Saving configuration...<br><small>Container ${i + 1} of ${containerEntries.length}: ${config.medicineName}</small></p>
          </div>
        `;
      }
      
      await apiCall('/containers', 'POST', {
        id: parseInt(id),
        medicineName: config.medicineName,
        quantity: config.quantity,
        intervalHours: config.intervalHours,
        intervalMinutes: config.intervalMinutes,
        startTime: config.startTime,
        selectedDays: config.selectedDays
      });
      
      // Small delay between saves - prevents ESP32 from getting overwhelmed
      await new Promise(resolve => setTimeout(resolve, 150));
    }
    
    console.log('✅ All containers saved successfully');
  } catch (error) {
    console.error('❌ Error saving containers:', error);
    throw new Error(`Failed to save container: ${error.message}`);
  }
}

async function saveHistory() {
    try {
        if (medicationHistory.length > 0) {
            const latestItem = medicationHistory[medicationHistory.length - 1];
            await apiCall('/history', 'POST', {
                container: latestItem.container,
                medicine: latestItem.medicine,
                quantity: latestItem.quantity,
                datetime: latestItem.datetime.toISOString(),
                status: latestItem.status
            });
        }
        console.log('History saved');
    } catch (error) {
        console.error('Error saving history:', error);
    }
}

async function saveRefillData() {
    try {
        for (const [containerId, data] of Object.entries(refillData)) {
            await apiCall('/refill', 'POST', {
                containerId: parseInt(containerId),
                totalPills: data.totalPills,
                remainingPills: data.remainingPills,
                lastRefill: data.lastRefill.toISOString()
            });
        }
        console.log('Refill data saved');
    } catch (error) {
        console.error('Error saving refill data:', error);
    }
}

async function saveContacts() {
    try {
        for (const contact of emergencyContacts) {
            if (!contact.id) {
                await apiCall('/contacts', 'POST', {
                    name: contact.name,
                    relation: contact.relation,
                    phone: contact.phone
                });
            }
        }
        console.log('Contacts saved');
    } catch (error) {
        console.error('Error saving contacts:', error);
    }
}

async function saveSettings() {
    try {
        await apiCall('/settings', 'POST', {
            isDarkMode: isDarkMode,
            accessCode: accessCode,
            customMedicines: customMedicines,
            notificationsEnabled: notificationsEnabled,
            patientName: patientName,
            smsSettings: smsSettings,
            systemPasscode: systemPasscode,            
            hasAgreedToTerms: hasAgreedToTerms    
        });
        console.log('Settings saved');
    } catch (error) {
        console.error('Error saving settings:', error);
    }
}

async function resetAllData() {
    if (!confirm('Are you sure you want to reset ALL data? This cannot be undone!')) {
        return;
    }
    
    try {
        await apiCall('/reset', 'POST');
        containers = {};
        pendingContainers = {};
        medicationHistory = [];
        refillData = {};
        emergencyContacts = [];
        customMedicines = [];
        isConfigured = false;
        accessCode = generateAccessCode();
        patientName = '';
        smsSettings = {
            phoneNumbers: [],
            selectedTemplate: 'default',
            customMessage: '',
            phoneFormat: 'philippines',
            timingOptions: {
                before: false,
                beforeMinutes: 15,
                exact: false,
                custom: false,
                customTime: '08:00'
            }
        };
        
        alert('All data has been reset!');
        location.reload();
    } catch (error) {
        console.error('Error resetting data:', error);
        alert('Failed to reset data');
    }
}

function confirmDeleteAll() {
    closeMenu();
    
    const confirmed = confirm(
        '⚠️ WARNING: DELETE ALL CONFIGURATION ⚠️\n\n' +
        'This will permanently delete:\n' +
        '• All container configurations\n' +
        '• All medication history\n' +
        '• All SMS settings\n' +
        '• All emergency contacts\n' +
        '• All refill data\n' +
        '• Patient information\n\n' +
        'This action CANNOT be undone!\n\n' +
        'Are you absolutely sure you want to continue?'
    );
    
    if (!confirmed) {
        return;
    }
    
    const finalConfirm = prompt(
        'Type "DELETE" (all caps) to confirm deletion:',
        ''
    );
    
    if (finalConfirm === 'DELETE') {
        resetAllData();
    } else {
        alert('Deletion cancelled. Your data is safe.');
    }
}

async function backupDatabase() {
    try {
        const response = await fetch(API_BASE + '/backup', {
            headers: { 'X-API-Key': API_KEY }
        });
        
        if (!response.ok) throw new Error('Backup failed');
        
        const blob = await response.blob();
        const url = window.URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = `medisync_backup_${new Date().toISOString().split('T')[0]}.db`;
        document.body.appendChild(a);
        a.click();
        window.URL.revokeObjectURL(url);
        document.body.removeChild(a);
        
        alert('Database backup downloaded!');
    } catch (error) {
        console.error('Error backing up database:', error);
        alert('Failed to backup database');
    }
}

async function deleteContainer(containerId) {
    const config = containers[containerId];
    
    if (!confirm(`Delete Container ${containerId} (${config.medicineName})?\n\nThis will remove the container configuration but keep history records.`)) {
        playClickSound(); // 🔥 NEW (user cancelled)
        return;
    }
    
    try {
        console.log('Deleting container:', containerId);
        
        await apiCall('/containers', 'DELETE', { id: parseInt(containerId) });
        console.log('Container deleted from database');
        
        if (refillData[containerId]) {
            await apiCall('/refill', 'DELETE', { containerId: parseInt(containerId) });
            delete refillData[containerId];
            console.log('Refill data deleted');
        }
        
        delete containers[containerId];
        isConfigured = Object.keys(containers).length > 0;
        
        playDeleteSound(); // 🔥 NEW
        alert(`Container ${containerId} deleted successfully!`);
        
        if (currentPage === 'summary') {
            generateSummary();
        } else if (currentPage === 'container-select') {
            generateContainerGrid();
        } else if (currentPage === 'refills') {
            generateRefillPage();
        } else if (currentPage === 'upcoming') {
            generateUpcomingPills();
        }
        
    } catch (error) {
        console.error('Error deleting container:', error);
        playErrorSound(); // 🔥 NEW
        alert('Failed to delete container. Please try again.');
    }
}

let smsSetupData = {
    patientName: '',
    phoneNumber: '',
    phoneFormat: 'philippines',
    timingOptions: {
        before: false,
        beforeMinutes: 15,
        exact: true,
    }
};

function handleStartButton() {
    initAudioContext();

    setTimeout(() => {
        playWelcomeSound();
        playStartSound();
    }, 0);

    if (systemPasscode && !isAuthenticated) {
        showPage('login');
    } else if (!systemPasscode && !hasAgreedToTerms) {
        // 🔥 CHANGED: Always allow closing now
        showPrivacyModal(true);  // User can close if they change their mind
    } else if (!systemPasscode && hasAgreedToTerms) {
        showPage('setup-passcode');
    } else if (isAuthenticated) {
        if (smsSettings.phoneNumbers.length === 0) {
            showPage('sms-prompt');
        } else {
            showPage('container-select');
        }
    }
}

function acceptTermsAndProceed() {
    const agreedCheckbox = document.getElementById('agreeTerms');
    
    if (!agreedCheckbox || !agreedCheckbox.checked) {
        playErrorSound();
        alert('Please read and agree to the Privacy Policy and Terms to continue.');
        return;
    }
    
    hasAgreedToTerms = true;
    closePrivacyModal(); // Close the modal
    
    playSuccessSound();
    
    // Continue to next step
    if (!systemPasscode) {
        showPage('setup-passcode');
    } else {
        showPage('container-select');
    }
}

async function createPasscode() {
    const newPasscode = document.getElementById('newPasscode').value;
    const confirmPasscode = document.getElementById('confirmPasscode').value;
    
    if (!newPasscode || newPasscode.length < 4) {
        playErrorSound(); // 🔥 NEW
        alert('❌ Passcode must be at least 4 digits');
        return;
    }
    
    if (!/^\d+$/.test(newPasscode)) {
        playErrorSound(); // 🔥 NEW
        alert('❌ Passcode must contain only numbers');
        return;
    }
    
    if (newPasscode !== confirmPasscode) {
        playErrorSound(); // 🔥 NEW
        alert('❌ Passcodes do not match');
        document.getElementById('confirmPasscode').value = '';
        return;
    }
    
    systemPasscode = newPasscode;
    isAuthenticated = true;
    hasAgreedToTerms = true;
    
    try {
        await saveSettings();
        
        playSuccessSound(); // 🔥 NEW
        alert('✅ Passcode created successfully!');

        if (smsSettings.phoneNumbers.length === 0) {
            showPage('sms-prompt');
        } else {
            showPage('container-select');
        }
    } catch (error) {
        console.error('Error saving passcode:', error);
        playErrorSound(); // 🔥 NEW
        alert('Failed to save passcode. Please try again.');
    }
}

async function verifyPasscode() {
    const enteredPasscode = document.getElementById('loginPasscode').value;
    
    if (!enteredPasscode) {
        alert('Please enter your passcode');
        return;
    }
    
    if (enteredPasscode === systemPasscode) {
        console.log('✅ Passcode verified');
        isAuthenticated = true;

        document.getElementById('loginPasscode').value = '';

        pageHistory = [];

        if (!reminderCheckInterval) {
            reminderCheckInterval = safeSetInterval(() => {
                const setupPages = ['sms-prompt', 'sms-setup-name', 'sms-setup-phone', 'sms-setup-timing', 'sms-setup-confirmation'];
                
                if (!setupPages.includes(currentPage)) {
                    checkForReminders();
                }
            }, 15000, 'Reminder Check');
        }
        
        alert('✅ Welcome back!');

        if (smsSettings.phoneNumbers.length === 0) {
            showPage('sms-prompt', false);
        } else if (Object.keys(containers).length === 0) {
            showPage('container-select', false);
        } else {
            showPage('upcoming', false);
        }
    } else {
        alert('❌ Incorrect passcode. Please try again.');
        document.getElementById('loginPasscode').value = '';
    }
}

function logout() {
    console.log('🔓 Logging out...');

    isAuthenticated = false;

    pageHistory = [];

    if (countdownInterval) {
        clearInterval(countdownInterval);
        countdownInterval = null;
    }
    
    if (reminderCheckInterval) {
        clearInterval(reminderCheckInterval);
        reminderCheckInterval = null;
    }

    cachedNextPill = null;
    currentReminder = null;

    closeMenu();

    showPage('login', false);
    
    console.log('✅ Logged out successfully');
}

function startSMSSetup() {
    smsSetupData = {
        patientName: patientName || '',
        phoneNumber: '',
        phoneFormat: 'philippines',
        timingOptions: {
            before: false,
            beforeMinutes: 15,
            exact: true,
            custom: false,
            customTime: '08:00'
        }
    };
    
    const nameInput = document.getElementById('smsSetupPatientName');
    if (nameInput) {
        nameInput.value = smsSetupData.patientName;
    }
    
    showPage('sms-setup-name');
}

function skipSMSSetup() {
    showPage('container-select');
}

function proceedToPhoneSetup() {
    const nameInput = document.getElementById('smsSetupPatientName');
    if (!nameInput) return;
    
    const name = nameInput.value.trim();

    if (!name) {
        alert('Please enter the patient name.');
        return;
    }

    if (!/^[A-Za-z\s]+$/.test(name)) {
        alert('❌ Patient name can only contain letters and spaces.\n\nNumbers and symbols are not allowed.');
        nameInput.value = '';
        nameInput.focus();
        return;
    }

    if (name.length < 2) {
        alert('Please enter a valid name (at least 2 characters).');
        return;
    }
    
    smsSetupData.patientName = name;
    showPage('sms-setup-phone');
}

function selectSetupPhoneFormat(format) {
    smsSetupData.phoneFormat = format;
    
    const philippines = document.getElementById('setup-format-philippines');
    const international = document.getElementById('setup-format-international');
    const example = document.getElementById('setupFormatExample');
    
    if (!philippines || !international || !example) return;
    
    philippines.classList.remove('selected');
    international.classList.remove('selected');
    
    if (format === 'philippines') {
        philippines.classList.add('selected');
        example.innerHTML = '<p>Example: +63 917 123 4567</p>';
    } else {
        international.classList.add('selected');
        example.innerHTML = '<p>Example: +1 555 123 4567 or +44 20 1234 5678</p>';
    }
}

function proceedToTimingSetup() {
    const phoneInput = document.getElementById('smsSetupPhoneNumber');
    if (!phoneInput) return;
    
    const phone = phoneInput.value.trim();
    
    if (!phone) {
        alert('Please enter a phone number.');
        return;
    }
    
    if (smsSetupData.phoneFormat === 'philippines') {
        if (!phone.startsWith('+63') && !phone.startsWith('09') && !phone.startsWith('9')) {
            alert('Please enter a valid Philippine phone number (e.g., +63 917 123 4567, 0917 123 4567, or 917 123 4567)');
            return;
        }
    } else {
        if (!phone.startsWith('+')) {
            alert('Please enter phone number with country code (e.g., +1 555 123 4567)');
            return;
        }
    }
    
    let normalizedPhone = phone;
    if (smsSetupData.phoneFormat === 'philippines') {
        normalizedPhone = phone.replace(/\s/g, '');
        if (normalizedPhone.startsWith('09')) {
            normalizedPhone = '+63' + normalizedPhone.substring(1);
        } else if (normalizedPhone.startsWith('9')) {
            normalizedPhone = '+63' + normalizedPhone;
        }
    }
    
    smsSetupData.phoneNumber = normalizedPhone;
    showPage('sms-setup-timing');
}

function toggleSetupTimingOption(option) {
    const checkbox = document.getElementById(`setup-timing-${option}`);
    if (!checkbox) return;
    
    smsSetupData.timingOptions[option] = checkbox.checked;
    
    if (option === 'before') {
        const beforeInput = document.getElementById('setupBeforeTimeInput');
        if (beforeInput) {
            beforeInput.classList.toggle('active', checkbox.checked);
        }
    } else if (option === 'custom') {
        const customInput = document.getElementById('setupCustomTimeInput');
        if (customInput) {
            customInput.classList.toggle('active', checkbox.checked);
        }
    }
}

function proceedToSMSConfirmation() {
    console.log('🔍 proceedToSMSConfirmation called');
    
    const beforeMinutes = document.getElementById('setupBeforeMinutes');
    if (beforeMinutes) {
        smsSetupData.timingOptions.beforeMinutes = parseInt(beforeMinutes.value) || 15;
        console.log('Before minutes:', smsSetupData.timingOptions.beforeMinutes);
    }
    
    const beforeCheckbox = document.getElementById('setup-timing-before');
    const exactCheckbox = document.getElementById('setup-timing-exact');
    
    console.log('Before checkbox:', beforeCheckbox?.checked);
    console.log('Exact checkbox:', exactCheckbox?.checked);
    
    smsSetupData.timingOptions.before = beforeCheckbox?.checked || false;
    smsSetupData.timingOptions.exact = exactCheckbox?.checked || false;
    
    console.log('SMS Setup Data:', smsSetupData);
    
    console.log('Calling generateSMSConfirmation...');
    generateSMSConfirmation();
    
    console.log('Calling showPage sms-setup-confirmation...');
    showPage('sms-setup-confirmation');
}

function generateSMSConfirmation() {
    const content = document.getElementById('smsConfirmationContent');
    if (!content) return;
    
    let timingText = [];
    if (smsSetupData.timingOptions.before) {
        timingText.push(`${smsSetupData.timingOptions.beforeMinutes} minutes before medication time`);
    }
    if (smsSetupData.timingOptions.exact) {
        timingText.push('At exact medication time');
    }
    if (smsSetupData.timingOptions.custom) {
    timingText.push(`Daily at ${smsSetupData.timingOptions.customTime}`);
    }
    
    if (timingText.length === 0) {
        timingText.push('At exact medication time (default)');
        smsSetupData.timingOptions.exact = true;
    }
    
    content.innerHTML = `
        <div class="setup-info-item">
            <strong>Patient Name</strong>
            <span>${smsSetupData.patientName}</span>
        </div>
        <div class="setup-info-item">
            <strong>Caregiver Phone</strong>
            <span>${smsSetupData.phoneNumber}</span>
        </div>
        <div class="setup-info-item">
            <strong>SMS Timing</strong>
            <ul class="setup-timing-list">
                ${timingText.map(t => `<li>${t}</li>`).join('')}
            </ul>
        </div>
    `;
}

async function confirmSMSSetup() {
    try {
        patientName = smsSetupData.patientName;
        
        smsSettings.phoneNumbers = [smsSetupData.phoneNumber];
        smsSettings.phoneFormat = smsSetupData.phoneFormat;
        smsSettings.timingOptions = { ...smsSetupData.timingOptions };
        
        await saveSettings();

        playSuccessSound();
        
        showPage('sms-setup-success');
        
        setTimeout(() => {
            showPage('container-select');
        }, 2000);
        
    } catch (error) {
        console.error('Error saving SMS setup:', error);
        alert('Failed to save SMS settings. Please try again.');
    }
}

async function init() {
    console.log('Initializing MediSync...');
    
    try {
        await loadDataFromAPI();
        generateContainerGrid();
        initializeRefillData();
        updateSOSButton();
        
        await checkSMSStatus();
        
        document.addEventListener('click', function(event) {
            const dropdown = document.getElementById('medicineOptions');
            const input = document.getElementById('medicineName');
            if (dropdown && input && !dropdown.contains(event.target) && event.target !== input) {
                dropdown.style.display = 'none';
            }
        });
        
        reminderCheckInterval = safeSetInterval(() => {
            const setupPages = ['sms-prompt', 'sms-setup-name', 'sms-setup-phone', 'sms-setup-timing', 'sms-setup-confirmation'];
            
            if (!setupPages.includes(currentPage)) {
                checkForReminders();
            }
        }, 15000, 'Reminder Check');
        requestNotificationPermission();
        
        console.log('MediSync initialized successfully');

        setInterval(() => {
            const oneHourAgo = Date.now() - 3600000;
            shownReminders = new Set(
                Array.from(shownReminders).filter(key => {
                    const timestamp = parseInt(key.split('_')[1]);
                    return timestamp > oneHourAgo;
                })
            );
            console.log('Cleaned up old reminders. Current count:', shownReminders.size);
        }, 3600000);
        
    } catch (error) {
        console.error('Initialization error:', error);
        alert('Failed to initialize application. Please check ESP32 connection.');
    }
}

function showPage(pageId, addToHistory = true) {
    playClickSound();
    if (countdownInterval) clearInterval(countdownInterval);

    const protectedPages = [
        'container-select', 'configuration', 'summary', 'upcoming', 
        'history', 'settings', 'caregiver', 'refills', 'sms-settings', 
        'next-container', 'sms-setup-name', 'sms-setup-phone', 
        'sms-setup-timing', 'sms-setup-confirmation'
    ];
    
    if (protectedPages.includes(pageId) && !isAuthenticated) {
        console.log('🔒 Access denied - authentication required');
        alert('🔒 Please log in to access this page');
        showPage('login', false);
        return;
    }
    
    console.log(`\n📄 [SHOW PAGE] ${pageId} (addToHistory: ${addToHistory})`);
    
    // Hide all pages
    document.querySelectorAll('.page').forEach(page => {
        page.classList.remove('active');
    });
    
    // Find and show target page
    const targetPage = document.getElementById(pageId);
    if (!targetPage) {
        console.error(`❌ Page not found: ${pageId}`);
        return;
    }
    
    targetPage.classList.add('active');
    currentPage = pageId;
    
    // ADD TO HISTORY ONLY IF TRUE (and not startup)
    if (addToHistory && pageId !== 'startup') {
        console.log(`✅ Added to history: ${pageId}`);
        pageHistory.push(pageId);
    }
    
    // Initialize page content
    try {
        if (pageId === 'container-select') {
            generateContainerGrid();
        } else if (pageId === 'summary') {
            generateSummary();
            if (isConfigured) {
                startCountdown('countdownTimer', 'timerValue', 'timerMedicine');
            }
                } else if (pageId === 'upcoming') {
            console.log('⏱️ Generating upcoming pills...');
            
            // Show page first, then load content
            setTimeout(() => {
                try {
                    generateUpcomingPills();
                    
                    // Start countdown after content is loaded
                    setTimeout(() => {
                        startCountdown('countdownTimer', 'timerValueUpcoming', 'timerMedicineUpcoming');
                    }, 100);
                } catch (error) {
                    console.error('Error loading upcoming page:', error);
                    const upcomingContent = document.getElementById('upcomingContent');
                    if (upcomingContent) {
                        upcomingContent.innerHTML = '<div class="empty-state"><div class="empty-state-icon">⚠️</div><p>Error loading medications. Please try refreshing.</p></div>';
                    }
                }
            }, 100);
        } else if (pageId === 'history') {
            generateHistory();
        } else if (pageId === 'caregiver') {
            generateCaregiverDashboard();
        } else if (pageId === 'refills') {
            generateRefillPage();
        } else if (pageId === 'sms-settings') {
            generateSMSSettingsPage();
        } else if (pageId === 'settings') {
            initializeSettingsPage();
        }
    } catch (error) {
        console.warn('⚠️ Warning initializing page:', error);
    }
    
    closeMenu();
    updateSOSButton();
    
    console.log(`✅ Page displayed: ${pageId}\n`);
}

function diagnosticPageCheck(pageId) {
    console.log(`\n📋 ===== DIAGNOSTIC CHECK FOR: ${pageId} =====`);
    
    const pageElement = document.getElementById(pageId);
    console.log(`1️⃣  Element exists: ${pageElement ? '✅ YES' : '❌ NO'}`);
    
    if (!pageElement) {
        console.error(`❌ CRITICAL: Element #${pageId} not found in DOM!`);
        return;
    }
    
    console.log(`2️⃣  Element display: ${window.getComputedStyle(pageElement).display}`);
    console.log(`3️⃣  Element opacity: ${window.getComputedStyle(pageElement).opacity}`);
    console.log(`4️⃣  Element visibility: ${window.getComputedStyle(pageElement).visibility}`);
    console.log(`5️⃣  Has .active class: ${pageElement.classList.contains('active') ? '✅ YES' : '❌ NO'}`);
    
    const children = pageElement.children.length;
    console.log(`6️⃣  Number of child elements: ${children}`);
    
    if (children > 0) {
        console.log(`7️⃣  First child element:`, pageElement.children[0].tagName, pageElement.children[0].className);
    }
    
    console.log(`8️⃣  Full class list: ${pageElement.className}`);
    
    const textContent = pageElement.innerText || pageElement.textContent;
    console.log(`9️⃣  Has text content: ${textContent && textContent.trim().length > 0 ? '✅ YES' : '❌ NO'}`);
    if (textContent) {
        console.log(`     Content preview: "${textContent.substring(0, 50)}..."`);
    }
    
    console.log(`📋 ===== END DIAGNOSTIC =====\n`);
}

function debugPageInitialization(pageId) {
    console.log(`ðŸ"§ [DEBUG] Initializing page: ${pageId}`);
    
    try {
        if (pageId === 'container-select') {
            console.log('âœ… Calling generateContainerGrid()');
            generateContainerGrid();
        } else if (pageId === 'summary') {
            console.log('âœ… Calling generateSummary()');
            generateSummary();
            if (isConfigured) {
                startCountdown('countdownTimer', 'timerValue', 'timerMedicine');
            }
        } else if (pageId === 'upcoming') {
            console.log('âœ… Calling generateUpcomingPills()');
            generateUpcomingPills();
            startCountdown('countdownTimer', 'timerValueUpcoming', 'timerMedicineUpcoming');
        } else if (pageId === 'history') {
            console.log('âœ… Calling generateHistory()');
            generateHistory();
        } else if (pageId === 'caregiver') {
            console.log('âœ… Calling generateCaregiverDashboard()');
            generateCaregiverDashboard();
        } else if (pageId === 'refills') {
            console.log('âœ… Calling generateRefillPage()');
            if (Object.keys(containers).length === 0) {
                console.warn('âš ï¸  No containers configured for refill page');
            }
            generateRefillPage();
        } else if (pageId === 'sms-settings') {
            console.log('âœ… Calling generateSMSSettingsPage()');
            generateSMSSettingsPage();
        } else if (pageId === 'settings') {
            console.log('âœ… Calling initializeSettingsPage()');
            initializeSettingsPage();
        }
        console.log(`âœ… [DEBUG] Page ${pageId} initialized successfully`);
    } catch (error) {
        console.error(`âŒ [ERROR] Failed to initialize ${pageId}:`, error);
        console.error('Stack:', error.stack);
    }
}

// ==================== BACK BUTTON WITH CONFIRMATION ====================

function goBackWithConfirmation() {
    console.log('🔙 Back button clicked!');
    console.log('📊 History state:', pageHistory);
    console.log('📍 Current page:', currentPage);
    
    const confirmBack = confirm(
        '⚠️ Are you sure you want to go back?\n\n' +
        'Any unsaved changes will be lost.'
    );
    
    if (confirmBack) {
        console.log('✅ User confirmed - going back');
        goBack();
    } else {
        console.log('❌ User cancelled');
    }
}

function goBack() {
    console.log('\n🔄 goBack() function called');
    console.log('📊 Page history array:', pageHistory);
    console.log('📍 Current page:', currentPage);
    console.log('📈 History length:', pageHistory.length);
    
    if (pageHistory.length > 0) {
        const removedPage = pageHistory.pop();
        console.log(`Removed from history: ${removedPage}`);
        
        const previousPage = pageHistory.length > 0 ? pageHistory[pageHistory.length - 1] : 'startup';
        
        console.log(`🎯 Going to previous page: ${previousPage}`);
        console.log(`📊 Remaining history:`, pageHistory);

        showPage(previousPage, false);
        
        console.log('✅ goBack() complete\n');
    } else {
        console.log('❌ No history found - going to startup');
        showPage('startup', false);
    }
}

function addCurrentPageToHistory() {
    if (pageHistory.length === 0 || pageHistory[pageHistory.length - 1] !== currentPage) {
        pageHistory.push(currentPage);
        console.log(`✅ Added ${currentPage} to history`);
        console.log('📊 History is now:', pageHistory);
    }
}

function goHome() {
    pageHistory = [];
    showPage('upcoming');
}

function navigateToPage(pageId) {
    console.log(`🚀 [NAVIGATE] Attempting to navigate to: ${pageId}`);

    const allowedWithoutConfig = [
        'startup', 
        'container-select', 
        'sms-settings', 
        'settings',
        'pill-containers' 
    ];
    
    if (!isConfigured && !allowedWithoutConfig.includes(pageId)) {
        alert('Please configure at least one container first.');
        closeMenu();
        return;
    }
    
    showPage(pageId);
    
    setTimeout(() => {
        try {
            if (pageId === 'refills') {
                console.log('🔄 Initializing refills page...');
                generateRefillPage();
            } else if (pageId === 'sms-settings') {
                console.log('🔄 Initializing SMS settings page...');
                generateSMSSettingsPage();
            } else if (pageId === 'settings') {
                console.log('🔄 Initializing settings page...');
                initializeSettingsPage();
            }
        } catch (error) {
            console.error(`❌ Error initializing ${pageId}:`, error);
        }
    }, 50);
}

function updateThemeButtons() {
    const toggleBtns = document.querySelectorAll('.theme-toggle');
    toggleBtns.forEach(btn => {
        btn.textContent = isDarkMode ? '☀️' : '🌙';
    });
}

function toggleTheme() {
    isDarkMode = !isDarkMode;
    document.body.setAttribute('data-theme', isDarkMode ? 'dark' : 'light');
    updateThemeButtons();
    saveSettings();
    playThemeToggleSound();
}

function toggleMenu() {
    const menu = document.getElementById('optionsMenu');
    const overlay = document.getElementById('menuOverlay');
    menu.classList.toggle('open');
    overlay.classList.toggle('open');
}

function closeMenu() {
    const menu = document.getElementById('optionsMenu');
    const overlay = document.getElementById('menuOverlay');
    menu.classList.remove('open');
    overlay.classList.remove('open');
}

function savePatientName() {
    const nameInput = document.getElementById('patientName');
    if (!nameInput) return;
    
    const name = nameInput.value.trim();
    if (!name) {
        playErrorSound(); // 🔥 NEW
        alert('Please enter a patient name.');
        return;
    }
    
    patientName = name;
    saveSettings();
    
    playSaveSound(); // 🔥 NEW
    alert('Patient name saved successfully!');
}

function initializeSettingsPage() {
    console.log('🔧 Initializing Settings Page...');
    
    const patientNameInput = document.getElementById('patientName');
    if (patientNameInput) {
        patientNameInput.value = patientName || '';
        console.log('Patient name loaded:', patientName);
    }
    
    const pushNotificationsCheckbox = document.getElementById('pushNotifications');
    if (pushNotificationsCheckbox) {
        pushNotificationsCheckbox.checked = notificationsEnabled;
        console.log('Push notifications:', notificationsEnabled);
    }
    
    const soundAlertsCheckbox = document.getElementById('soundAlerts');
    if (soundAlertsCheckbox) {
        soundAlertsCheckbox.checked = true; 
        console.log('Sound alerts: enabled');
    }
    
    const sosEnabledCheckbox = document.getElementById('sosEnabled');
    if (sosEnabledCheckbox) {
        sosEnabledCheckbox.checked = true; 
        console.log('SOS button: enabled');
    }
    
    console.log('✅ Settings page initialized');
}

function generateContainerGrid() {
    const grid = document.getElementById('containerGrid');
    grid.innerHTML = '';
    
    console.log('🔍 DEBUG: containers object:', containers);
    console.log('🔍 DEBUG: containers keys:', Object.keys(containers));
    
    for (let i = 1; i <= 5; i++) {
        const card = document.createElement('div');
        
        const isConfiguredAndSaved = containers[i] ? true : false;
        const isPending = pendingContainers[i] ? true : false;
        
        let cardClass = 'container-card';
        let isClickable = true;
        let headerText = `Container ${i}`;
        let statusBadge = '';
        let detailsHTML = '';
        
        if (isConfiguredAndSaved) {
            // ✅ CONFIGURED - Green, locked
            cardClass = 'container-card configured-locked';
            const config = containers[i];
            
            console.log(`📦 Container ${i} config:`, config);
            
            const intervalText = config.intervalHours > 0 ? 
                `${config.intervalHours}h ${config.intervalMinutes}m` : 
                `${config.intervalMinutes}m`;
            const daysCount = config.selectedDays ? config.selectedDays.length : 0;
            
            statusBadge = '<span class="status-badge locked">🔒 Configured</span>';
            detailsHTML = `
                <div class="container-details">
                    <div class="detail-row">
                        <span class="label">Medicine:</span>
                        <span class="value">${config.medicineName || 'N/A'}</span>
                    </div>
                    <div class="detail-row">
                        <span class="label">Dose:</span>
                        <span class="value">${config.quantity || 0} pill(s) every ${intervalText}</span>
                    </div>
                    <div class="detail-row">
                        <span class="label">Time:</span>
                        <span class="value">${config.startTime || 'N/A'} • ${daysCount}x/week</span>
                    </div>
                </div>
            `;
            isClickable = false;
            
        } else if (isPending) {
            // ⏳ PENDING - Yellow
            cardClass = 'container-card pending-edit';
            const config = pendingContainers[i];
            statusBadge = '<span class="status-badge pending">⧗ Pending</span>';
            detailsHTML = `<p style="color: var(--warning-color); font-weight: 600; margin: 0;">⧗ ${config.medicineName}</p>`;
            isClickable = false;
            
        } else {
            // 📝 AVAILABLE - Blue
            cardClass = 'container-card available-editable';
            statusBadge = '<span class="status-badge available">+ Add</span>';
            detailsHTML = '<p style="color: var(--text-secondary); margin: 0;">Click to configure new medication</p>';
            isClickable = true;
        }
        
        card.className = cardClass;
        
        card.innerHTML = `
            <div class="container-header">
                <h3>${headerText}</h3>
                ${statusBadge}
            </div>
            ${detailsHTML}
        `;

        if (isClickable) {
            card.style.cursor = 'pointer';
            card.onclick = () => selectContainer(i);
        } else {
            card.style.cursor = 'not-allowed';
        }
        
        grid.appendChild(card);
    }
}

function selectContainer(containerId) {
    currentContainer = containerId;
    document.getElementById('currentContainer').textContent = containerId;
    
    document.getElementById('medicineName').value = '';
    document.getElementById('quantity').textContent = '1';
    document.getElementById('intervalHours').value = '8';
    document.getElementById('intervalMinutes').value = '0';
    document.getElementById('startTime').value = '08:00';
    
    document.querySelectorAll('.day-checkbox-full input').forEach(cb => cb.checked = true);
    
    showPage('configuration');
}

function showMedicineDropdown() {
    const dropdown = document.getElementById('medicineOptions');
    const input = document.getElementById('medicineName');
    
    if (!dropdown) return;
    
    const searchTerm = input ? input.value : '';
    populateMedicineDropdown(searchTerm);
    dropdown.style.display = 'block';
}

function populateMedicineDropdown(searchTerm = '') {
    const dropdown = document.getElementById('medicineOptions');
    if (!dropdown) return;
    
    dropdown.innerHTML = '';
    
    const allMedicines = [...medicines, ...customMedicines].sort();
    const filteredMedicines = searchTerm 
        ? allMedicines.filter(med => med.toLowerCase().includes(searchTerm.toLowerCase()))
        : allMedicines;
    
    if (searchTerm && filteredMedicines.length === 0) {
        const addPrompt = document.createElement('div');
        addPrompt.className = 'add-medicine-prompt';
        addPrompt.innerHTML = `<span>➕</span> "${searchTerm}" not found. Click to add it`;
        addPrompt.onclick = (e) => {
            e.stopPropagation();
            addCustomMedicine(searchTerm);
        };
        dropdown.appendChild(addPrompt);
        return;
    }
    
    if (searchTerm && !allMedicines.some(med => med.toLowerCase() === searchTerm.toLowerCase())) {
        const addPrompt = document.createElement('div');
        addPrompt.className = 'add-medicine-prompt';
        addPrompt.innerHTML = `<span>➕</span> Can't find "${searchTerm}"? Click to add`;
        addPrompt.onclick = (e) => {
            e.stopPropagation();
            addCustomMedicine(searchTerm);
        };
        dropdown.appendChild(addPrompt);
    }
    
    filteredMedicines.forEach(medicine => {
        const option = document.createElement('div');
        option.className = customMedicines.includes(medicine) ? 'medicine-option custom' : 'medicine-option';
        option.textContent = medicine;
        option.onclick = (e) => {
            e.stopPropagation();
            selectMedicine(medicine);
        };
        dropdown.appendChild(option);
    });
}

function filterMedicines() {
    const input = document.getElementById('medicineName');
    const dropdown = document.getElementById('medicineOptions');
    
    if (!input || !dropdown) return;
    
    dropdown.style.display = 'block';
    populateMedicineDropdown(input.value);
}

function selectMedicine(medicine) {
    const input = document.getElementById('medicineName');
    const dropdown = document.getElementById('medicineOptions');
    
    if (input) input.value = medicine;
    if (dropdown) dropdown.style.display = 'none';
}

async function addCustomMedicine(medicineName = '') {
    const input = document.getElementById('medicineName');
    let customMed = medicineName || (input ? input.value.trim() : '');
    
    if (!customMed) {
        alert('Please enter a medicine name.');
        return;
    }
    
    customMed = customMed.split(' ').map(word => 
        word.charAt(0).toUpperCase() + word.slice(1).toLowerCase()
    ).join(' ');
    
    const allMedicines = [...medicines, ...customMedicines];
    const existingMed = allMedicines.find(med => med.toLowerCase() === customMed.toLowerCase());
    
    if (existingMed) {
        alert('This medicine already exists.');
        selectMedicine(existingMed);
        return;
    }
    
    customMedicines.push(customMed);
    customMedicines.sort();
    
    if (input) input.value = customMed;
    const dropdown = document.getElementById('medicineOptions');
    if (dropdown) dropdown.style.display = 'none';
    
    await saveSettings();
    
    alert(`"${customMed}" added to medicine list!`);
}

function changeQuantity(delta) {
    const quantityElement = document.getElementById('quantity');
    let quantity = parseInt(quantityElement.textContent);
    quantity = Math.max(1, Math.min(10, quantity + delta));
    quantityElement.textContent = quantity;
}

function saveConfiguration() {
    const medicineName = document.getElementById('medicineName').value;
    const quantity = parseInt(document.getElementById('quantity').textContent);
    const intervalHours = parseInt(document.getElementById('intervalHours').value) || 0;
    const intervalMinutes = parseInt(document.getElementById('intervalMinutes').value) || 0;
    const startTime = document.getElementById('startTime').value;
    
    if (!medicineName) {
        playErrorSound(); // 🔥 NEW
        alert('Please select a medicine name.');
        return;
    }
    
    if (intervalHours === 0 && intervalMinutes === 0) {
        playErrorSound(); // 🔥 NEW
        alert('Please set a valid interval.');
        return;
    }
    
    const checkedDays = document.querySelectorAll('.day-checkbox-full input:checked');
    if (checkedDays.length === 0) {
        playErrorSound(); // 🔥 NEW
        alert('Please select at least one day.');
        return;
    }
    
    let selectedDays = [];
    checkedDays.forEach(cb => selectedDays.push(cb.value));
    
    pendingContainers[currentContainer] = {
        medicineName,
        quantity,
        intervalHours,
        intervalMinutes,
        startTime,
        selectedDays
    };

    playSaveSound(); // 🔥 NEW
    
    const totalConfigured = Object.keys(containers).length + Object.keys(pendingContainers).length;

    if (totalConfigured >= 5) {
        containers = { ...containers, ...pendingContainers };
        pendingContainers = {};
        showPage('summary');
    } else {
        showPage('next-container');
    }
}

function addAnotherContainer() {
    const totalConfigured = Object.keys(containers).length + Object.keys(pendingContainers).length;
    if (totalConfigured >= 5) {
        alert('All containers are configured!');
        containers = { ...containers, ...pendingContainers };
        pendingContainers = {};
        showPage('summary');
        return;
    }
    showPage('container-select');
}

function showSummary() {
    containers = { ...containers, ...pendingContainers };
    pendingContainers = {};
    showPage('summary');
}

function generateSummary() {
    const summaryContent = document.getElementById('summaryContent');
    const countdownTimer = document.getElementById('countdownTimer');
    
    // 🔥 Show loading
    summaryContent.innerHTML = `
        <div class="loading-container-small">
            <div class="loading-spinner-small"></div>
            <p class="loading-text-small">Loading summary...</p>
        </div>
    `;
    
    setTimeout(() => {
        summaryContent.innerHTML = '';
        
        if (Object.keys(containers).length === 0) {
            summaryContent.innerHTML = `
                <div class="empty-state">
                    <div class="empty-state-icon">🔭</div>
                    <p>No containers configured yet.</p>
                </div>
            `;
            countdownTimer.style.display = 'none';
            return;
        }
        
        countdownTimer.style.display = 'block';
        
        Object.keys(containers).forEach(containerId => {
            const config = containers[containerId];
            const card = document.createElement('div');
            card.className = 'summary-card';
            
            const intervalText = config.intervalHours > 0 ? 
                `${config.intervalHours}h ${config.intervalMinutes}m` : 
                `${config.intervalMinutes}m`;
            
            const daysText = config.selectedDays.map(d => d.charAt(0).toUpperCase() + d.slice(1, 3)).join(', ');
            
            card.innerHTML = `
                <div class="summary-header">
                    <h3>Container ${containerId}</h3>
                    <div style="display: flex; gap: 8px;">
                        <button class="change-btn" onclick="editContainer(${containerId})">Change</button>
                        <button class="dispense-btn" onclick="deleteContainer(${containerId})">Delete</button>
                    </div>
                </div>
                <p><strong>Medicine:</strong> ${config.medicineName}</p>
                <p><strong>Quantity:</strong> ${config.quantity} pill(s)</p>
                <p><strong>First Take:</strong> ${config.startTime}</p>
                <p><strong>Take Every:</strong> ${intervalText}</p>
                <p><strong>Days:</strong> ${daysText}</p>
            `;
            
            summaryContent.appendChild(card);
        });
    }, 100);
}

function editContainer(containerId) {
    currentContainer = containerId;
    const config = containers[containerId];
    
    document.getElementById('currentContainer').textContent = containerId;
    document.getElementById('medicineName').value = config.medicineName;
    document.getElementById('quantity').textContent = config.quantity;
    document.getElementById('intervalHours').value = config.intervalHours;
    document.getElementById('intervalMinutes').value = config.intervalMinutes;
    document.getElementById('startTime').value = config.startTime;
    
    document.querySelectorAll('.day-checkbox-full input').forEach(cb => cb.checked = false);
    
    config.selectedDays.forEach(day => {
        const checkbox = document.querySelector(`.day-checkbox-full input[value="${day}"]`);
        if (checkbox) checkbox.checked = true;
    });
    
    showPage('configuration');
}

async function confirmSummary() {
    try {
        console.log('📄 Saving containers...');
        console.log('📦 Containers to save:', Object.keys(containers).length);
        
        if (Object.keys(containers).length === 0) {
            alert('❌ No containers configured yet!');
            return;
        }
        
        // 🔥 Show progress in summary content
        const summaryContent = document.getElementById('summaryContent');
        if (summaryContent) {
            summaryContent.innerHTML = `
                <div class="loading-container">
                    <div class="loading-spinner"></div>
                    <p class="loading-text">Saving configuration...</p>
                </div>
            `;
        }
        
        // Save each container with progress updates
        const containerEntries = Object.entries(containers);
        for (let i = 0; i < containerEntries.length; i++) {
            const [id, config] = containerEntries[i];
            
            console.log(`Saving Container ${i + 1}/${containerEntries.length}: ${config.medicineName}`);
            
            // Update progress
            if (summaryContent) {
                summaryContent.innerHTML = `
                    <div class="loading-container">
                        <div class="loading-spinner"></div>
                        <p class="loading-text">Saving container ${i + 1} of ${containerEntries.length}<br><small>${config.medicineName}</small></p>
                    </div>
                `;
            }
            
            await fetch('/api/containers', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json',
                    'X-API-Key': API_KEY
                },
                body: JSON.stringify({
                    id: parseInt(id),
                    medicineName: config.medicineName,
                    quantity: config.quantity,
                    intervalHours: config.intervalHours,
                    intervalMinutes: config.intervalMinutes,
                    startTime: config.startTime,
                    selectedDays: config.selectedDays
                })
            }).then(response => {
                console.log(`Response status: ${response.status}`);
                if (!response.ok) {
                    throw new Error(`HTTP ${response.status}: Failed to save container ${id}`);
                }
                return response.json();
            }).then(data => {
                console.log(`✅ Container ${id} saved:`, data);
            });
            
            await new Promise(resolve => setTimeout(resolve, 150));
        }
        
        console.log('✅ All containers saved successfully');

        pendingContainers = {};
        isConfigured = Object.keys(containers).length > 0;
        initializeRefillData();

        await saveSettings();
        console.log('✅ Settings saved');

        // Clear cache for upcoming pills
        cachedNextPill = null;
        lastPillCacheTime = 0;

        playSuccessSound(); // ✅ Play sound BEFORE alert
        alert('✅ Configuration saved successfully!');

        showPage('upcoming');

        // Force regenerate upcoming pills with new schedule
        setTimeout(() => {
            generateUpcomingPills();
            startCountdown('countdownTimer', 'timerValueUpcoming', 'timerMedicineUpcoming');
        }, 100);

        // Force regenerate upcoming pills with new schedule
        setTimeout(() => {
            generateUpcomingPills();
            startCountdown('countdownTimer', 'timerValueUpcoming', 'timerMedicineUpcoming');
        }, 100);;
        
    } catch (error) {
        console.error('❌ Error saving configuration:', error);
        playErrorSound();
        console.error('Error details:', error.message);
        alert('❌ Failed to save configuration.\n\nError: ' + error.message + '\n\nCheck console for details (F12)');
    }
}

function startCountdown(timerId, valueId, medicineId) {
  if (countdownInterval) {
    clearInterval(countdownInterval);
  }
  
  const timerElement = document.getElementById(timerId);
  const valueElement = document.getElementById(valueId);
  const medicineElement = document.getElementById(medicineId);
  
  if (!timerElement || !valueElement || !medicineElement) {
    return;
  }
  
  console.log('⏱️ Starting countdown...');
  
  // ✅ DON'T call getNextPill() - use cached version or simple lookup
  let startingPill = null;
  
  if (cachedNextPill) {
    startingPill = cachedNextPill;
  } else {
    // Quick lookup without full calculation
    const now = new Date();
    const allPills = calculateUpcomingPills();
    
    if (allPills.length > 0) {
      startingPill = allPills[0];
      cachedNextPill = startingPill;
    }
  }
  
  if (!startingPill) {
    valueElement.textContent = '--:--:--';
    medicineElement.textContent = 'No medications';
    return;
  }
  
  console.log('🎯 Countdown target:', startingPill.medicine, 'at', startingPill.time);
  
  function updateCountdown() {
    const now = new Date();
    const diff = startingPill.datetime - now;
    
    if (diff < -120000) {
      console.log('⸗ï¸ Countdown ended - time passed');
      valueElement.textContent = '--:--:--';
      medicineElement.textContent = 'Medication time passed';
      clearInterval(countdownInterval);
      cachedNextPill = null;
      return;
    }
    
    if (diff <= 0) {
      valueElement.textContent = '00:00:00';
      medicineElement.textContent = `${startingPill.medicine} - DUE NOW!`;
      return;
    }
    
    const totalSeconds = Math.floor(diff / 1000);
    const displayHours = Math.floor(totalSeconds / 3600);
    const displayMinutes = Math.floor((totalSeconds % 3600) / 60);
    const displaySeconds = totalSeconds % 60;
    
    const formattedTime = 
      `${String(displayHours).padStart(2, '0')}:${String(displayMinutes).padStart(2, '0')}:${String(displaySeconds).padStart(2, '0')}`;
    
    valueElement.textContent = formattedTime;
    medicineElement.textContent = `${startingPill.medicine} (Container ${startingPill.container})`;
  }
  
  updateCountdown();  // Call once immediately
  countdownInterval = setInterval(updateCountdown, 1000);
}

function getNextPill() {
    if (cachedNextPill) {
        const now = new Date();
        const timeUntil = cachedNextPill.datetime - now;
        if (timeUntil > 10000 || (timeUntil > -120000 && timeUntil < 0)) {
            return cachedNextPill;
        }
        
        console.log('⏰ Cache expired, recalculating...');
    }
    
    const pills = calculateUpcomingPills();
    
    if (pills.length === 0) {
        cachedNextPill = null;
        return null;
    }
    
    cachedNextPill = pills[0];
    lastPillCacheTime = Date.now();
    
    console.log('📌 New pill cached:', cachedNextPill.medicine, 'at', cachedNextPill.time);
    
    return cachedNextPill;
}

function checkForReminders() {
    if (!isConfigured || currentPage === 'reminder') return;
    
    const nextPill = getNextPill();
    if (!nextPill) return;
    
    const now = new Date();
    const diff = nextPill.datetime - now;
    
    if (diff <= 60000 && diff > -60000) {
        const reminderKey = `${nextPill.container}_${nextPill.datetime.getTime()}`;
        if (shownReminders.has(reminderKey)) {
            return;
        }
        
        if (currentReminder && 
            currentReminder.container === nextPill.container &&
            Math.abs(currentReminder.datetime - nextPill.datetime) < 120000) {
            return;
        }
        
        currentReminder = nextPill;
        shownReminders.add(reminderKey);
        showReminder(nextPill);
        
        triggerSMSReminder(nextPill);
    }
}

function showReminder(pill) {
    document.getElementById('reminderMedicine').textContent = pill.medicine;
    document.getElementById('reminderDetails').innerHTML = `
        <p><strong>Container ${pill.container}</strong></p>
        <p>Take ${pill.quantity} pill(s)</p>
        <p>${pill.time}</p>
    `;
    showPage('reminder', false);
}

function markAsDone() {
    if (currentReminder) {
        medicationHistory.push({
            container: currentReminder.container,
            medicine: currentReminder.medicine,
            quantity: currentReminder.quantity,
            datetime: new Date(),
            status: 'taken'
        });
        
        saveHistory();
        updateRefillData(currentReminder.container, currentReminder.quantity);
        currentReminder = null;
    }
    
    showPage('upcoming');
}

function generateUpcomingPills() {
    const upcomingContent = document.getElementById('upcomingContent');
    if (!upcomingContent) {
        console.error('upcomingContent element not found');
        return;
    }
    
    // 🔥 NEW: Show loading
    upcomingContent.innerHTML = `
        <div class="loading-container">
            <div class="loading-spinner"></div>
            <p class="loading-text">Loading medications...</p>
        </div>
    `;
    
    // Calculate pills with a small delay to show loading
    setTimeout(() => {
        let upcomingPills = [];
        try {
            upcomingPills = calculateUpcomingPills();
        } catch (error) {
            console.error('Error calculating pills:', error);
            upcomingContent.innerHTML = `
                <div class="empty-state">
                    <div class="empty-state-icon">⚠️</div>
                    <p>Error loading medications. Please refresh.</p>
                </div>
            `;
            return;
        }
        
        if (upcomingPills.length === 0) {
            upcomingContent.innerHTML = `
                <div class="empty-state">
                    <div class="empty-state-icon">💊</div>
                    <p>No upcoming medications scheduled.</p>
                </div>
            `;
            return;
        }
        
        // Clear loading and show content
        upcomingContent.innerHTML = '';
        
        const displayCount = Math.min(3, upcomingPills.length);
        
        upcomingPills.slice(0, displayCount).forEach((pill, index) => {
            const pillCard = document.createElement('div');
            pillCard.className = 'pill-schedule';
            
            const isNext = index === 0;
            const now = new Date();
            const timeUntil = pill.datetime - now;
            const minutesUntil = Math.floor(timeUntil / 60000);
            const canDispenseNow = isNext && minutesUntil <= 10 && minutesUntil > -2;
            
            let dispenseBtnHTML = '';
            if (canDispenseNow) {
                dispenseBtnHTML = `<button class="dispense-btn enabled" onclick="dispenseNow(${pill.container}, '${pill.medicine}')">Dispense Now</button>`;
            } else if (isNext && minutesUntil > 10) {
                dispenseBtnHTML = `<button class="dispense-btn" disabled title="Available in ${minutesUntil - 10} minutes">⏳ Too Early</button>`;
            } else if (isNext && minutesUntil <= -2) {
                dispenseBtnHTML = `<button class="dispense-btn" disabled style="background: var(--text-secondary);">⏸ Missed</button>`;
            } else {
                dispenseBtnHTML = `<button class="dispense-btn" disabled>⭐ Next Up</button>`;
            }
            
            pillCard.innerHTML = `
                <div class="pill-header">
                    <h3>${pill.medicine} - Container ${pill.container}</h3>
                    ${dispenseBtnHTML}
                </div>
                <p><strong>Date:</strong> ${pill.date}</p>
                <p><strong>Day:</strong> ${pill.day}</p>
                <p><strong>Time:</strong> ${pill.time}</p>
                <p><strong>Quantity:</strong> ${pill.quantity} pill(s)</p>
                ${canDispenseNow ? '<p style="color: var(--success-color); font-weight: 600; margin-top: 8px;">✅ Ready to dispense!</p>' : ''}
            `;
            
            upcomingContent.appendChild(pillCard);
        });
    }, 100);
}

function calculateUpcomingPills() {
    const pills = [];
    const now = new Date();
    const seenTimes = new Set();
    
    console.log('📄 Calculating upcoming pills...');
    console.log('Current time:', now.toLocaleString());
    
    Object.keys(containers).forEach(containerId => {
        const config = containers[containerId];
        const [hours, minutes] = config.startTime.split(':').map(Number);
        
        console.log(`\nChecking Container ${containerId}: ${config.medicineName}`);
        console.log(`  Start time: ${config.startTime}`);
        console.log(`  Interval: ${config.intervalHours}h ${config.intervalMinutes}m`);
        console.log(`  Selected days:`, config.selectedDays);
        
        const dayMap = {
            'sunday': 0, 'monday': 1, 'tuesday': 2, 'wednesday': 3,
            'thursday': 4, 'friday': 5, 'saturday': 6
        };
        
        const intervalMs = (config.intervalHours * 60 + config.intervalMinutes) * 60 * 1000;
        
        config.selectedDays.forEach(dayName => {
            const targetDayOfWeek = dayMap[dayName.toLowerCase()];
            
            let checkDate = new Date(now);
            checkDate.setHours(hours, minutes, 0, 0);
            
            // ✅ FIX: Only check today and tomorrow (not 7 days ahead)
            for (let dayOffset = 0; dayOffset <= 1; dayOffset++) {
                let currentCheckDate = new Date(checkDate);
                currentCheckDate.setDate(currentCheckDate.getDate() + dayOffset);
                
                if (currentCheckDate.getDay() === targetDayOfWeek) {
                    // ✅ FIX: Limit dose calculations to 5 doses per day (not 100)
                    for (let doseNum = 0; doseNum < 5; doseNum++) {
                        const thisDoseTime = new Date(currentCheckDate.getTime() + (doseNum * intervalMs));
                        
                        // Only add if in the future
                        if (thisDoseTime > new Date(now.getTime() + 5000)) {
                            const timeKey = `${thisDoseTime.getTime()}_${containerId}`;
                            
                            if (!seenTimes.has(timeKey)) {
                                seenTimes.add(timeKey);
                                
                                pills.push({
                                    container: parseInt(containerId),
                                    medicine: config.medicineName,
                                    quantity: config.quantity,
                                    datetime: thisDoseTime,
                                    date: thisDoseTime.toLocaleDateString(),
                                    day: thisDoseTime.toLocaleDateString('en-US', { weekday: 'long' }),
                                    time: thisDoseTime.toLocaleTimeString('en-US', { hour: '2-digit', minute: '2-digit' })
                                });
                                
                                console.log(`  ✅ Added dose: ${thisDoseTime.toLocaleTimeString()}`);
                            }
                        }
                    }
                    break; // Found the day, move to next container
                }
            }
        });
    });
    
    pills.sort((a, b) => a.datetime - b.datetime);
    
    console.log(`\n✅ Total upcoming pills: ${pills.length}`);
    if (pills.length > 0) {
        console.log('Next pill:', pills[0].medicine, 'at', pills[0].time);
    }
    
    return pills;
}

async function dispenseNow(containerId, medicineName) {
    const config = containers[containerId];
    
    const btn = event.target;
    if (btn.disabled || btn.classList.contains('dispensing')) return;
    
    const confirmDispense = confirm(
        `Are you sure you want to dispense now?\n\n` +
        `Medicine: ${medicineName}\n` +
        `Container: ${containerId}\n` +
        `Quantity: ${config.quantity} pill(s)`
    );
    
    if (!confirmDispense) return;
    
    try {
        const originalText = btn.textContent;
        btn.disabled = true;
        btn.classList.add('dispensing');
        
        // 🔥 NEW: Show inline spinner
        btn.innerHTML = '<span class="inline-spinner"></span>Dispensing...';
        btn.style.background = 'var(--warning-color)';
        
        console.log(`🎯 Triggering manual dispense for Container ${containerId}`);
        
        const response = await fetch(API_BASE + '/manualDispense', {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
                'X-API-Key': API_KEY
            },
            body: JSON.stringify({
                container: containerId
            })
        });
        
        const result = await response.json();
        
        if (response.ok && result.success) {
            console.log('✅ Dispense command sent successfully');
            
            btn.innerHTML = '✅ Dispensing...';
            btn.style.background = 'var(--success-color)';
            
            if (document.getElementById('soundAlerts')?.checked) {
                playDispenseSound();
            }
            if (notificationsEnabled) {
                sendNotification('💊 Dispensing', `${medicineName} is being dispensed from Container ${containerId}`);
            }
            
            await new Promise(resolve => setTimeout(resolve, 4000));
            
            medicationHistory.push({
                container: containerId,
                medicine: medicineName,
                quantity: config.quantity,
                datetime: new Date(),
                status: 'taken'
            });
            
            await saveHistory();
            updateRefillData(containerId, config.quantity);
            
            setTimeout(() => {
                btn.disabled = false;
                btn.classList.remove('dispensing');
                btn.textContent = originalText;
                btn.style.background = '';
                
                if (currentPage === 'upcoming') {
                    generateUpcomingPills();
                }
            }, 1000);
            
            alert(`✅ Successfully dispensed ${config.quantity} ${medicineName} pill(s) from Container ${containerId}`);
            
        } else {
            throw new Error(result.error || 'Dispense failed');
        }
        
    } catch (error) {
        console.error('❌ Error during dispense:', error);
        
        const btn = event.target;
        btn.disabled = false;
        btn.classList.remove('dispensing');
        btn.textContent = '⚠️ Error';
        btn.style.background = 'var(--danger-color)';
        
        setTimeout(() => {
            btn.textContent = 'Dispense Now';
            btn.style.background = '';
        }, 2000);
        
        alert(`❌ Failed to dispense medication\n\nError: ${error.message}\n\nPlease check:\n- ESP32 is connected\n- Servo motor is powered\n- Container is properly positioned`);
    }
}

function generateHistory() {
    const historyContent = document.getElementById('historyContent');
    
    // 🔥 Show loading
    historyContent.innerHTML = `
        <div class="loading-container">
            <div class="loading-spinner"></div>
            <p class="loading-text">Loading history...</p>
        </div>
    `;
    
    setTimeout(() => {
        historyContent.innerHTML = '';
        
        let filteredHistory = [...medicationHistory];
        filteredHistory.sort((a, b) => b.datetime - a.datetime);
        
        if (filteredHistory.length === 0) {
            historyContent.innerHTML = `
                <div class="empty-state">
                    <div class="empty-state-icon">📋</div>
                    <p>No history records found.</p>
                </div>
            `;
            return;
        }
        
        filteredHistory.forEach((item, index) => {
            const historyItem = document.createElement('div');
            historyItem.className = `history-item ${item.status}`;
            
            const hasMedia = index % 2 === 0;
            const mediaType = index % 4 === 0 ? 'video' : 'photo';
            
            historyItem.innerHTML = `
                <div class="history-item-content">
                    <div class="history-header">
                        <h4>${item.medicine}</h4>
                        <span class="status-badge ${item.status}">${item.status.toUpperCase()}</span>
                    </div>
                    <p><strong>Container:</strong> ${item.container}</p>
                    <p><strong>Quantity:</strong> ${item.quantity} pill(s)</p>
                    <p><strong>Date:</strong> ${item.datetime.toLocaleDateString()}</p>
                    <p><strong>Time:</strong> ${item.datetime.toLocaleTimeString('en-US', { hour: '2-digit', minute: '2-digit' })}</p>
                </div>
                ${hasMedia ? `<button class="media-icon-btn" onclick="viewMedia(${index}, '${mediaType}', '${item.medicine}', '${item.datetime.toLocaleString()}')">📷</button>` : ''}
            `;
            
            historyContent.appendChild(historyItem);
        });
    }, 150);
}

function viewMedia(index, type, medicine, datetime) {
  const item = medicationHistory[index];
  checkAndShowImages(item.id, medicine, datetime);
}

function checkAndShowImages(historyId, medicine, datetime) {
  fetch(`/api/images?historyId=${historyId}`)
    .then(response => response.json())
    .then(images => {
      if (images.length > 0) {
        showImageCarousel(images, medicine, datetime);
      } else {
        showErrorModal('No verification images available for this medication.');
      }
    })
    .catch(error => {
      console.error('Error fetching images:', error);
      showErrorModal('Unable to load verification images. Camera may be offline.');
    });
}

function showImageCarousel(imageUrls, medicine, datetime) {
  const modal = document.getElementById('mediaModal');
  const container = document.getElementById('mediaContainer');
  
  let currentImageIndex = 0;
  
  container.innerHTML = `
    <div class="image-carousel">
      <div class="carousel-image-container">
        <img src="${imageUrls[0]}" id="carouselImage" alt="Medication verification">
      </div>
      <div class="carousel-controls">
        <button class="carousel-btn" onclick="changeImage(-1)">❮</button>
        <span class="image-counter">1 / ${imageUrls.length}</span>
        <button class="carousel-btn" onclick="changeImage(1)">❯</button>
      </div>
      <div class="carousel-dots">
        ${imageUrls.map((_, index) => 
          `<span class="dot ${index === 0 ? 'active' : ''}" onclick="goToImage(${index})"></span>`
        ).join('')}
      </div>
    </div>
    <div class="media-info">
      <h3>Medication Verification</h3>
      <p><strong>Medicine:</strong> ${medicine}</p>
      <p><strong>Date/Time:</strong> ${datetime}</p>
      <p><strong>Status:</strong> Verified - 7-second photo sequence</p>
    </div>
  `;
  window.currentCarousel = {
    images: imageUrls,
    currentIndex: 0
  };
  
  modal.classList.add('active');
}

function changeImage(direction) {
  const carousel = window.currentCarousel;
  if (!carousel) return;
  
  let newIndex = carousel.currentIndex + direction;
  if (newIndex < 0) newIndex = carousel.images.length - 1;
  if (newIndex >= carousel.images.length) newIndex = 0;
  
  goToImage(newIndex);
}

function goToImage(index) {
  const carousel = window.currentCarousel;
  if (!carousel || index < 0 || index >= carousel.images.length) return;
  
  const img = document.getElementById('carouselImage');
  const counter = document.querySelector('.image-counter');
  const dots = document.querySelectorAll('.dot');
  
  img.src = carousel.images[index];
  counter.textContent = `${index + 1} / ${carousel.images.length}`;
  
  dots.forEach((dot, i) => {
    dot.classList.toggle('active', i === index);
  });
  
  carousel.currentIndex = index;
}

function showErrorModal(message) {
  const modal = document.getElementById('mediaModal');
  const container = document.getElementById('mediaContainer');
  
  container.innerHTML = `
    <div class="error-state">
      <div class="error-icon">📷</div>
      <h3>Camera Unavailable</h3>
      <p>${message}</p>
      <button class="secondary-btn" onclick="closeMediaModal()">Close</button>
    </div>
  `;
  
  modal.classList.add('active');
}

function closeMediaModal() {
    const modal = document.getElementById('mediaModal');
    modal.classList.remove('active');
    
    const videos = modal.querySelectorAll('video');
    videos.forEach(video => {
        video.pause();
        video.currentTime = 0;
    });
}
let privacyModalReadOnly = false;

function showPrivacyModal(canClose = true) {
    const modal = document.getElementById('privacyModalOverlay');
    const closeBtn = document.getElementById('closePrivacyBtn');
    
    if (modal) {
        modal.classList.add('active');
        
        if (closeBtn) {
            closeBtn.style.display = 'flex';  
        }

        const agreeCheckbox = document.getElementById('agreeTerms');
        if (agreeCheckbox) {
            agreeCheckbox.checked = false;
        }

        privacyModalReadOnly = false;
        updatePrivacyModalDisplay();
    }
}

function openPrivacyFromMenu() {
    closeMenu();

    privacyModalReadOnly = true;
    
    const modal = document.getElementById('privacyModalOverlay');
    if (modal) {
        modal.classList.add('active');
    }
    
    const closeBtn = document.getElementById('closePrivacyBtn');
    if (closeBtn) {
        closeBtn.style.display = 'flex';  
    }

    updatePrivacyModalDisplay();
}

function updatePrivacyModalDisplay() {
    const footer = document.querySelector('.privacy-modal-footer');
    const header = document.querySelector('.privacy-modal-header');
    const agreeCheckbox = document.getElementById('agreeTerms');
    const agreeLabel = document.querySelector('label[for="agreeTerms"]');
    const continueBtn = document.querySelector('.privacy-modal-footer .main-btn');
    
    console.log('updatePrivacyModalDisplay called - Read-only mode:', privacyModalReadOnly);
    console.log('Footer:', footer);
    console.log('Checkbox:', agreeCheckbox);
    console.log('Continue button:', continueBtn);
    
    if (privacyModalReadOnly) {
        console.log('Setting to READ-ONLY mode');

        if (footer) {
            footer.style.display = 'none';
            footer.style.visibility = 'hidden';
            footer.style.height = '0';
            footer.style.padding = '0';
            footer.style.border = 'none';
            console.log('Footer hidden');
        }
        if (agreeCheckbox) {
            agreeCheckbox.style.display = 'none';
            agreeCheckbox.style.visibility = 'hidden';
            console.log('Checkbox hidden');
        }
        
        if (agreeLabel) {
            agreeLabel.style.display = 'none';
            agreeLabel.style.visibility = 'hidden';
            console.log('Checkbox label hidden');
        }

        if (continueBtn) {
            continueBtn.style.display = 'none';
            continueBtn.style.visibility = 'hidden';
            console.log('Continue button hidden');
        }

        if (header) {
            let badge = header.querySelector('.read-only-badge');
            if (!badge) {
                badge = document.createElement('span');
                badge.className = 'read-only-badge';
                badge.textContent = '📖 Read-Only';
                header.insertBefore(badge, header.querySelector('.close-privacy-modal'));
                console.log('Read-only badge added');
            }
        }
        
    } else {
        console.log('Setting to SETUP mode');

        if (footer) {
            footer.style.display = 'flex';
            footer.style.visibility = 'visible';
            footer.style.height = 'auto';
            footer.style.padding = '20px 24px';
            footer.style.border = '2px solid var(--border-color)';
            console.log('Footer visible');
        }

        if (agreeCheckbox) {
            agreeCheckbox.style.display = 'flex';
            agreeCheckbox.style.visibility = 'visible';
            console.log('Checkbox visible');
        }

        if (agreeLabel) {
            agreeLabel.style.display = 'flex';
            agreeLabel.style.visibility = 'visible';
            console.log('Checkbox label visible');
        }

        if (continueBtn) {
            continueBtn.style.display = 'block';
            continueBtn.style.visibility = 'visible';
            console.log('Continue button visible');
        }
        const badge = header?.querySelector('.read-only-badge');
        if (badge) {
            badge.remove();
            console.log('Read-only badge removed');
        }
    }
}

function closePrivacyModal() {
    const modal = document.getElementById('privacyModalOverlay');
    const agreeCheckbox = document.getElementById('agreeTerms');
    if (!privacyModalReadOnly && !hasAgreedToTerms && currentPage === 'startup' && !agreeCheckbox.checked) {
        const confirmClose = confirm(
            'You have not agreed to the Privacy Policy & Terms.\n\n' +
            'You will need to agree before using MediSync.\n\n' +
            'Close anyway?'
        );
        
        if (!confirmClose) {
            return; 
        }
    }
    if (modal) {
        modal.classList.remove('active');
    }
    privacyModalReadOnly = false;
    if (!hasAgreedToTerms && currentPage === 'startup') {
        showPage('startup', false);
    }
}

function generateAccessCode() {
    return Math.random().toString(36).substring(2, 8).toUpperCase();
}

function generateCaregiverDashboard() {
    const contactsContainer = document.getElementById('emergencyContacts');
    
    // 🔥 Show loading for contacts
    contactsContainer.innerHTML = `
        <div class="loading-container-small">
            <div class="loading-spinner-small"></div>
            <p class="loading-text-small">Loading contacts...</p>
        </div>
    `;
    
    setTimeout(() => {
        const taken = medicationHistory.filter(h => h.status === 'taken').length;
        const total = medicationHistory.length;
        const adherenceRate = total > 0 ? Math.round((taken / total) * 100) : 0;
        
        document.getElementById('adherenceRate').textContent = adherenceRate + '%';
        document.getElementById('totalDoses').textContent = total;
        
        contactsContainer.innerHTML = '';
        
        if (emergencyContacts.length === 0) {
            contactsContainer.innerHTML = '<p class="help-text">No emergency contacts added yet.</p>';
        } else {
            emergencyContacts.forEach((contact) => {
                const contactCard = document.createElement('div');
                contactCard.className = 'emergency-contact';
                contactCard.innerHTML = `
                    <div class="contact-info">
                        <h4>${contact.name}</h4>
                        <p>${contact.relation} • ${contact.phone}</p>
                    </div>
                    <button class="call-btn" onclick="callContact('${contact.phone}')">📞</button>
                `;
                contactsContainer.appendChild(contactCard);
            });
        }
    }, 100);
}

function addEmergencyContact() {
    // 1️⃣ GET NAME (letters and spaces only)
    const name = prompt('Enter contact name:');
    if (!name) {
        playClickSound();
        return;
    }
    
    // ❌ VALIDATE: No numbers or symbols allowed
    if (!/^[A-Za-z\s]+$/.test(name)) {
        playErrorSound();
        alert('❌ Contact name can only contain letters and spaces.\n\nNumbers and symbols are not allowed.');
        return;
    }
    
    if (name.length < 2) {
        playErrorSound();
        alert('Please enter a valid name (at least 2 characters).');
        return;
    }
    
    // 2️⃣ GET RELATION (letters and spaces only)
    const relation = prompt('Enter relation (e.g., Doctor, Family):');
    if (!relation) {
        playClickSound();
        return;
    }
    
    // ❌ VALIDATE: No numbers or symbols allowed
    if (!/^[A-Za-z\s]+$/.test(relation)) {
        playErrorSound();
        alert('❌ Relation can only contain letters and spaces.\n\nNumbers and symbols are not allowed.');
        return;
    }
    
   // 3️⃣ GET PHONE NUMBER (numbers only, flexible format)
    const phone = prompt('Enter phone number:\n\nAccepted formats:\n• +63 917 123 4567\n• 0917 123 4567\n• 917 123 4567');
    if (!phone) {
        playClickSound();
        return;
    }

    // ❌ VALIDATE: Must be valid Philippine number
    let cleanedPhone = phone.replace(/\s/g, ''); // Remove spaces

    // Convert to +63 format if needed
    if (cleanedPhone.startsWith('0')) {
        cleanedPhone = '+63' + cleanedPhone.substring(1);
    } else if (cleanedPhone.startsWith('9')) {
        cleanedPhone = '+63' + cleanedPhone;
    } else if (!cleanedPhone.startsWith('+63')) {
        playErrorSound();
        alert('❌ Invalid phone number format.\n\nAccepted formats:\n• +63 917 123 4567\n• 0917 123 4567\n• 917 123 4567');
        return;
    }

    // Final validation: Must be +63 followed by 10 digits
    if (!/^\+63\d{10}$/.test(cleanedPhone)) {
        playErrorSound();
        alert('❌ Invalid phone number.\n\nMust be 10 digits after country code.\n\nExamples:\n• +63 917 123 4567\n• 0917 123 4567\n• 917 123 4567');
        return;
    }

    // ✅ ALL VALIDATIONS PASSED - Save contact
    emergencyContacts.push({ name, relation, phone: cleanedPhone }); // Save as +63 format
    
    // ✅ ALL VALIDATIONS PASSED - Save contact
    emergencyContacts.push({ name, relation, phone });
    saveContacts();
    playSaveSound();
    
    loadDataFromAPI().then(() => {
        generateCaregiverDashboard();
        alert('✅ Emergency contact added successfully!');
    });
}

function callContact(phone) {
    if (confirm(`Call ${phone}?`)) {
        window.location.href = `tel:${phone}`;
    }
}

function copyAccessCode() {
    const code = document.getElementById('accessCode').textContent;
    navigator.clipboard.writeText(code).then(() => {
        alert('Access code copied to clipboard!');
    }).catch(() => {
        alert('Failed to copy code. Code: ' + code);
    });
}

function initializeRefillData() {
    Object.keys(containers).forEach(id => {
        if (!refillData[id]) {
            refillData[id] = {
                totalPills: 30,
                remainingPills: 30,
                lastRefill: new Date()
            };
        }
    });
}

function updateRefillData(containerId, pillsTaken) {
    if (!refillData[containerId]) {
        refillData[containerId] = {
            totalPills: 30,
            remainingPills: 30,
            lastRefill: new Date()
        };
    }
    
    refillData[containerId].remainingPills -= pillsTaken;
    
    saveRefillData();
    
    const remaining = refillData[containerId].remainingPills;
    const total = refillData[containerId].totalPills;
    const percentage = (remaining / total) * 100;
    
    if (percentage <= 20 && percentage > 0) {
        sendNotification('Refill Reminder', 
            `${containers[containerId].medicineName} is running low. Only ${remaining} pills remaining.`);
    } else if (remaining <= 0) {
        sendNotification('Urgent: Out of Medication', 
            `${containers[containerId].medicineName} is out of stock!`);
    }
}

function generateRefillPage() {
    console.log('📄 Generating Refill Page...');
    
    try {
        const refillContent = document.getElementById('refillContent');
        
        if (!refillContent) {
            console.error('❌ refillContent element not found');
            return;
        }
        
        // 🔥 Show loading
        refillContent.innerHTML = `
            <div class="loading-container">
                <div class="loading-spinner"></div>
                <p class="loading-text">Loading refill data...</p>
            </div>
        `;
        
        setTimeout(() => {
            refillContent.innerHTML = '';
            
            console.log(`  • Total containers: ${Object.keys(containers).length}`);
            
            if (Object.keys(containers).length === 0) {
                console.warn('⚠️  No containers configured');
                refillContent.innerHTML = `
                    <div class="empty-state">
                        <div class="empty-state-icon">💊</div>
                        <p>No containers configured yet.</p>
                    </div>
                `;
                return;
            }
            
            Object.keys(containers).forEach(containerId => {
                console.log(`  • Processing container ${containerId}`);
                
                const config = containers[containerId];
                const refill = refillData[containerId] || { totalPills: 30, remainingPills: 30 };
                
                const remaining = refill.remainingPills;
                const total = refill.totalPills;
                const percentage = Math.max(0, (remaining / total) * 100);
                
                let status = 'good';
                let statusText = 'Good Stock';
                if (percentage <= 20) {
                    status = 'low';
                    statusText = 'Low Stock';
                } else if (percentage <= 50) {
                    status = 'medium';
                    statusText = 'Medium Stock';
                }
                
                const card = document.createElement('div');
                card.className = `refill-card ${status === 'low' ? 'low-stock' : ''}`;
                card.innerHTML = `
                    <div class="refill-header">
                        <h3>${config.medicineName}</h3>
                        <span class="refill-status ${status}">${statusText}</span>
                    </div>
                    <p>Container ${containerId}</p>
                    <div class="pills-remaining">${remaining} / ${total} pills</div>
                    <div class="progress-bar">
                        <div class="progress-fill" style="width: ${percentage}%"></div>
                    </div>
                    <div class="refill-actions">
                        <button class="refill-btn" onclick="markAsRefilled(${containerId})">Mark as Refilled</button>
                        <button class="refill-btn" onclick="adjustPillCount(${containerId})">Adjust Count</button>
                    </div>
                `;
                
                refillContent.appendChild(card);
            });
            
            console.log('✅ Refill page generated successfully');
        }, 150);
    } catch (error) {
        console.error('❌ Error in generateRefillPage:', error);
    }
}

function markAsRefilled(containerId) {
    const amount = prompt('How many pills did you add?', '30');
    if (amount && !isNaN(amount)) {
        const pills = parseInt(amount);
        if (!refillData[containerId]) {
            refillData[containerId] = { totalPills: 30, remainingPills: 0, lastRefill: new Date() };
        }
        refillData[containerId].remainingPills += pills;
        refillData[containerId].totalPills = Math.max(refillData[containerId].totalPills, refillData[containerId].remainingPills);
        refillData[containerId].lastRefill = new Date();
        
        saveRefillData();
        
        playRefillSound(); // 🔥 NEW
        alert(`Added ${pills} pills to ${containers[containerId].medicineName}`);
        generateRefillPage();
    } else if (amount) {
        playErrorSound(); // 🔥 NEW (invalid input)
    }
}

function adjustPillCount(containerId) {
    const current = refillData[containerId]?.remainingPills || 0;
    const newCount = prompt(`Current count: ${current} pills. Enter new count:`, current);
    
    if (newCount && !isNaN(newCount)) {
        const pills = parseInt(newCount);
        if (!refillData[containerId]) {
            refillData[containerId] = { totalPills: 30, remainingPills: 0, lastRefill: new Date() };
        }
        refillData[containerId].remainingPills = pills;
        refillData[containerId].totalPills = Math.max(refillData[containerId].totalPills, pills);
        
        saveRefillData();
        
        playSaveSound(); // 🔥 NEW
        alert(`Updated ${containers[containerId].medicineName} to ${pills} pills`);
        generateRefillPage();
    } else if (newCount) {
        playErrorSound(); // 🔥 NEW (invalid input)
    }
}

function generateSMSSettingsPage() {
    console.log('📱 Generating SMS Settings Page...');
    
    try {
        const phoneListElement = document.getElementById('phoneList');
        const formatPhilippines = document.getElementById('format-philippines');
        const formatInternational = document.getElementById('format-international');
        
        if (!phoneListElement) {
            console.error('❌ phoneList element not found');
            return;
        }
        
        console.log('  • Generating phone list...');
        generatePhoneList();
        
        console.log('  • Updating phone format UI...');
        updatePhoneFormatUI();
        
        console.log('  • Updating template selection...');
        updateTemplateSelection();
        
        console.log('  • Updating timing options...');
        updateTimingOptions();
        
        console.log('  • Updating message preview...');
        updateMessagePreview();
        
        console.log('  • Checking SMS status...');
        checkSMSStatus();
        
        console.log('✅ SMS Settings page generated successfully');
    } catch (error) {
        console.error('❌ Error in generateSMSSettingsPage:', error);
    }
}

function generatePhoneList() {
    console.log('📞 Generating phone list...');
    
    const phoneList = document.getElementById('phoneList');
    if (!phoneList) {
        console.error('❌ phoneList element not found in DOM');
        return;
    }
    
    phoneList.innerHTML = '';
    
    if (smsSettings.phoneNumbers.length === 0) {
        console.log('  • No phone numbers configured');
        phoneList.innerHTML = '<p class="help-text">No phone numbers added yet. Add at least one to enable SMS notifications.</p>';
        return;
    }
    
    console.log(`  • Found ${smsSettings.phoneNumbers.length} phone numbers`);
    
    smsSettings.phoneNumbers.forEach((phone, index) => {
        console.log(`    - Phone ${index + 1}: ${phone}`);
        
        const phoneItem = document.createElement('div');
        phoneItem.className = index === 0 ? 'phone-item primary' : 'phone-item';
        
        phoneItem.innerHTML = `
            <div class="phone-details">
                <h4>${phone}${index === 0 ? '<span class="primary-badge">PRIMARY</span>' : ''}</h4>
                <p>Caregiver ${index + 1}</p>
            </div>
            <button class="delete-phone-btn" onclick="deletePhoneNumber(${index})">Delete</button>
        `;
        
        phoneList.appendChild(phoneItem);
    });
}

function selectPhoneFormat(format) {
    smsSettings.phoneFormat = format;
    updatePhoneFormatUI();
}

function updatePhoneFormatUI() {
    const philippines = document.getElementById('format-philippines');
    const international = document.getElementById('format-international');
    const example = document.getElementById('formatExample');
    
    if (!philippines || !international || !example) return;
    
    philippines.classList.remove('selected');
    international.classList.remove('selected');
    
    if (smsSettings.phoneFormat === 'philippines') {
        philippines.classList.add('selected');
        example.innerHTML = '<p>Example: +63 917 123 4567</p>';
    } else {
        international.classList.add('selected');
        example.innerHTML = '<p>Example: +1 555 123 4567 or +44 20 1234 5678</p>';
    }
}

function addPhoneNumber() {
    const input = document.getElementById('newPhoneNumber');
    if (!input) return;
    
    const phone = input.value.trim();
    
    if (!phone) {
        playErrorSound();
        alert('Please enter a phone number.');
        return;
    }
    
    if (smsSettings.phoneFormat === 'philippines') {
        // Accept: +63, 639, 09, or 9 formats
        if (!phone.startsWith('+63') && !phone.startsWith('639') && 
            !phone.startsWith('09') && !phone.startsWith('9')) {
            playErrorSound();
            alert('Please enter a valid Philippine phone number (e.g., +63 917 123 4567, 639171234567, 09171234567, or 9171234567)');
            return;
        }
    } else {
        if (!phone.startsWith('+')) {
            playErrorSound();
            alert('Please enter phone number with country code (e.g., +1 555 123 4567)');
            return;
        }
    }
    
    let normalizedPhone = phone.replace(/\s/g, '');
    
    if (smsSettings.phoneFormat === 'philippines') {
        // Handle 639XXXXXXXXX format (NEW)
        if (normalizedPhone.startsWith('639') && normalizedPhone.length === 12) {
            normalizedPhone = '+' + normalizedPhone; // → +639XXXXXXXXX
        }
        // Handle 09XXXXXXXXX format
        else if (normalizedPhone.startsWith('09')) {
            normalizedPhone = '+63' + normalizedPhone.substring(1);
        } 
        // Handle 9XXXXXXXXX format
        else if (normalizedPhone.startsWith('9')) {
            normalizedPhone = '+63' + normalizedPhone;
        }
        // Already has +63
        else if (normalizedPhone.startsWith('+63')) {
            // Keep as is
        }
        
        // Validate final length (must be +63 + 10 digits = 13 characters)
        if (normalizedPhone.length !== 13) {
            playErrorSound();
            alert('Invalid phone number length. Must be 11 digits (e.g., 09171234567).\nYou entered: ' + phone);
            return;
        }
    }
    
    if (smsSettings.phoneNumbers.includes(normalizedPhone)) {
        playErrorSound(); // 🔥 NEW
        alert('This phone number is already added.');
        return;
    }
    
    smsSettings.phoneNumbers.push(normalizedPhone);
    input.value = '';
    
    generatePhoneList();
    
    playSaveSound(); // 🔥 NEW
    alert('Phone number added successfully!');
}

function formatPhoneNumber(input) {
    let value = input.value.replace(/\D/g, '');
    
    // Handle 639XXXXXXXXX format (NEW)
    if (value.startsWith('639') && value.length === 12) {
        value = value.substring(2); // Remove '63', keep 9XXXXXXXXX
    }
    // Handle +63 prefix
    else if (value.startsWith('63')) {
        value = value.substring(2);
    } 
    // Handle 09 prefix
    else if (value.startsWith('0')) {
        value = value.substring(1);
    }
    
    // Format with spaces
    if (value.length > 6) {
        input.value = '+63 ' + value.substring(0, 3) + ' ' + value.substring(3, 6) + ' ' + value.substring(6, 10);
    } else if (value.length > 3) {
        input.value = '+63 ' + value.substring(0, 3) + ' ' + value.substring(3);
    } else if (value.length > 0) {
        input.value = '+63 ' + value;
    } else {
        input.value = '+63 ';
    }
}

function deletePhoneNumber(index) {
    if (smsSettings.phoneNumbers.length === 1) {
        if (!confirm('This is your only phone number. Deleting it will disable SMS notifications. Continue?')) {
            return;
        }
    }
    
    smsSettings.phoneNumbers.splice(index, 1);
    generatePhoneList();
}

function selectTemplate(template) {
    smsSettings.selectedTemplate = template;
    updateTemplateSelection();
    updateMessagePreview();
    
    const customGroup = document.getElementById('customMessageGroup');
    if (customGroup) {
        customGroup.style.display = template === 'custom' ? 'block' : 'none';
    }
}

function updateTemplateSelection() {
    ['default', 'simple', 'detailed', 'custom'].forEach(t => {
        const elem = document.getElementById(`template-${t}`);
        if (elem) {
            elem.classList.remove('selected');
            if (t === smsSettings.selectedTemplate) {
                elem.classList.add('selected');
            }
        }
    });
}

function updateMessagePreview() {
    const preview = document.getElementById('messagePreview');
    if (!preview) return;
    
    let message = '';
    
    if (smsSettings.selectedTemplate === 'custom') {
        const customInput = document.getElementById('customMessage');
        message = customInput ? customInput.value : smsSettings.customMessage;
        if (!message) {
            message = 'Enter your custom message above';
        }
    } else {
        message = smsTemplates[smsSettings.selectedTemplate];
    }
    
    // Replace variables with example values
    const examplePatient = patientName || 'John Doe';
    message = message.replace(/\[PATIENT\]/g, `<span class="variable-tag">${examplePatient}</span>`);
    message = message.replace(/\[MEDICINE\]/g, '<span class="variable-tag">Aspirin</span>');
    message = message.replace(/\[QUANTITY\]/g, '<span class="variable-tag">2</span>');
    message = message.replace(/\[TIME\]/g, '<span class="variable-tag">08:00 AM</span>');
    message = message.replace(/\[CONTAINER\]/g, '<span class="variable-tag">1</span>');
    message = message.replace(/\[DATE\]/g, '<span class="variable-tag">' + new Date().toLocaleDateString() + '</span>');
    
    preview.innerHTML = message;
}

function toggleTimingOption(option) {
    const checkbox = document.getElementById(`timing-${option}`);
    if (!checkbox) return;
    
    smsSettings.timingOptions[option] = checkbox.checked;
    
    if (option === 'before') {
        const beforeInput = document.getElementById('beforeTimeInput');
        if (beforeInput) {
            beforeInput.classList.toggle('active', checkbox.checked);
        }
    } else if (option === 'custom') {
        const customInput = document.getElementById('customTimeInput');
        if (customInput) {
            customInput.classList.toggle('active', checkbox.checked);
        }
    }
}

function updateTimingOptions() {
    Object.keys(smsSettings.timingOptions).forEach(key => {
        if (key !== 'beforeMinutes' && key !== 'customTime') {
            const checkbox = document.getElementById(`timing-${key}`);
            if (checkbox) {
                checkbox.checked = smsSettings.timingOptions[key];
            }
        }
    });
    
    const beforeMinutes = document.getElementById('beforeMinutes');
    if (beforeMinutes) {
        beforeMinutes.value = smsSettings.timingOptions.beforeMinutes;
    }
    
    const beforeInput = document.getElementById('beforeTimeInput');
    if (beforeInput) {
        beforeInput.classList.toggle('active', smsSettings.timingOptions.before);
    }
}

function saveSMSSettings() {
    if (smsSettings.phoneNumbers.length === 0) {
        playErrorSound(); // 🔥 NEW
        alert('Please add at least one phone number to enable SMS notifications.');
        return;
    }
    
    if (!patientName) {
        const shouldAddName = confirm('No patient name set. SMS will work better with a patient name. Would you like to add it now?');
        if (shouldAddName) {
            showPage('settings');
            return;
        }
    }
    
    if (smsSettings.selectedTemplate === 'custom') {
        const customInput = document.getElementById('customMessage');
        if (customInput) {
            smsSettings.customMessage = customInput.value.trim();
            if (!smsSettings.customMessage) {
                playErrorSound(); // 🔥 NEW
                alert('Please enter a custom message.');
                return;
            }
        }
    }
    
    const beforeMinutes = document.getElementById('beforeMinutes');
    if (beforeMinutes) {
        smsSettings.timingOptions.beforeMinutes = parseInt(beforeMinutes.value) || 15;
    }
    
    saveSettings();
    
    playSaveSound(); // 🔥 NEW
    alert('SMS settings saved successfully!');
}

async function sendTestSMS() {
    if (smsSettings.phoneNumbers.length === 0) {
        alert('Please add at least one phone number first.');
        return;
    }
    
    const message = generateSMSMessage({
        patient: patientName || 'John Doe',
        medicine: 'Test Medicine',
        quantity: 1,
        time: '08:00 AM',
        container: '1',
        date: new Date().toLocaleDateString()
    });
    
    console.log('Sending test SMS...');
    
    const testBtn = document.querySelector('.test-sms-btn');
    if (testBtn) {
        testBtn.disabled = true;
        testBtn.textContent = '📱 Sending...';
    }
    
    try {
        const response = await fetch(API_BASE + '/sms/test', {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
                'X-API-Key': API_KEY
            },
            body: JSON.stringify({
                phoneNumber: smsSettings.phoneNumbers[0],
                message: message,
                phoneFormat: smsSettings.phoneFormat
            })
        });
        
        const result = await response.json();
        
        if (response.ok && result.success) {
            alert('✅ Test SMS sent successfully!\n\nTo: ' + smsSettings.phoneNumbers[0] + '\n\nMessage:\n' + message);
        } else {
            alert('❌ Failed to send SMS\n\nError: ' + (result.error || 'Unknown error') + '\n\nDetails: ' + (result.details || 'Check ESP32 Serial Monitor'));
        }
    } catch (error) {
        console.error('Error sending test SMS:', error);
        alert('❌ Failed to send test SMS\n\nError: ' + error.message + '\n\nPlease check:\n- ESP32 connection\n- SIM800L power and wiring\n- SIM card has credit');
    } finally {
        if (testBtn) {
            testBtn.disabled = false;
            testBtn.textContent = '📱 Send Test SMS';
        }
    }
}

async function checkSMSStatus() {
    try {
        const response = await fetch(API_BASE + '/sms/status', {
            headers: { 'X-API-Key': API_KEY }
        });
        
        if (response.ok) {
            const status = await response.json();
            console.log('SMS Status:', status);
            
            updateSMSStatusUI(status);
            
            return status;
        }
    } catch (error) {
        console.error('Failed to check SMS status:', error);
    }
    
    return null;
}

function updateSMSStatusUI(status) {
    const smsStatusIndicator = document.getElementById('smsStatusIndicator');
    if (smsStatusIndicator) {
        if (status.sim800Ready) {
            smsStatusIndicator.innerHTML = '✅ SMS Ready | Sent today: ' + status.smsSentToday;
            smsStatusIndicator.style.color = 'var(--success-color)';
            smsStatusIndicator.style.background = 'var(--background-color)';
            smsStatusIndicator.style.padding = '12px';
            smsStatusIndicator.style.borderRadius = '8px';
            smsStatusIndicator.style.marginBottom = '16px';
            smsStatusIndicator.style.textAlign = 'center';
            smsStatusIndicator.style.fontWeight = '600';
        } else {
            // 🔥 NEW: User-friendly conditional messages
            let userMessage = '⚠️ SMS text reminders are currently unavailable';
            
            if (status.lastError) {
                const errorLower = status.lastError.toLowerCase();
                
                // Detect specific issues and show simple hints
                if (errorLower.includes('signal') || errorLower.includes('antenna')) {
                    userMessage += ' (No signal detected)';
                } else if (errorLower.includes('sim') || errorLower.includes('card')) {
                    userMessage += ' (SIM card issue)';
                } else if (errorLower.includes('network') || errorLower.includes('registration')) {
                    userMessage += ' (Network connection problem)';
                } else if (errorLower.includes('timeout') || errorLower.includes('communicate')) {
                    userMessage += ' (Connection problem)';
                } else if (errorLower.includes('credit') || errorLower.includes('515') || errorLower.includes('500')) {
                    userMessage += ' (Check SIM credit)';
                } else {
                    userMessage += ' (Technical issue)';
                }
            }
            
            smsStatusIndicator.innerHTML = userMessage;
            smsStatusIndicator.style.color = 'var(--danger-color)';
            smsStatusIndicator.style.background = 'var(--background-color)';
            smsStatusIndicator.style.padding = '12px';
            smsStatusIndicator.style.borderRadius = '8px';
            smsStatusIndicator.style.marginBottom = '16px';
            smsStatusIndicator.style.textAlign = 'center';
            smsStatusIndicator.style.fontWeight = '600';
        }
    }  
}  

function generateSMSMessage(data) {
    let message = '';
    
    if (smsSettings.selectedTemplate === 'custom') {
        message = smsSettings.customMessage;
    } else {
        message = smsTemplates[smsSettings.selectedTemplate];
    }
    
    message = message.replace(/\[PATIENT\]/g, data.patient);
    message = message.replace(/\[MEDICINE\]/g, data.medicine);
    message = message.replace(/\[QUANTITY\]/g, data.quantity);
    message = message.replace(/\[TIME\]/g, data.time);
    message = message.replace(/\[CONTAINER\]/g, data.container);
    message = message.replace(/\[DATE\]/g, data.date);
    
    return message;
}

function triggerSMSReminder(pill) {
    if (smsSettings.phoneNumbers.length === 0) return;
    
    const message = generateSMSMessage({
        patient: patientName || 'Patient',
        medicine: pill.medicine,
        quantity: pill.quantity,
        time: pill.time,
        container: pill.container,
        date: new Date().toLocaleDateString()
    });
    
    console.log('SMS Reminder triggered!');
    console.log('To:', smsSettings.phoneNumbers);
    console.log('Message:', message);
}

function requestNotificationPermission() {
    if ('Notification' in window && Notification.permission === 'default') {
        Notification.requestPermission().then(permission => {
            if (permission === 'granted') {
                notificationsEnabled = true;
                if (document.getElementById('pushNotifications')) {
                    document.getElementById('pushNotifications').checked = true;
                }
            }
        });
    } else if (Notification.permission === 'granted') {
        notificationsEnabled = true;
        if (document.getElementById('pushNotifications')) {
            document.getElementById('pushNotifications').checked = true;
        }
    }
}

function toggleNotifications() {
    const checkbox = document.getElementById('pushNotifications');
    if (checkbox.checked) {
        if ('Notification' in window) {
            Notification.requestPermission().then(permission => {
                if (permission === 'granted') {
                    notificationsEnabled = true;
                    saveSettings();
                    alert('Notifications enabled!');
                } else {
                    checkbox.checked = false;
                    alert('Please enable notifications in your browser settings.');
                }
            });
        } else {
            checkbox.checked = false;
            alert('Notifications not supported in this browser.');
        }
    } else {
        notificationsEnabled = false;
        saveSettings();
    }
}

function sendNotification(title, body) {
    if (notificationsEnabled && 'Notification' in window && Notification.permission === 'granted') {
        const notification = new Notification(title, {
            body: body,
            icon: '💊',
            badge: '💊',
            vibrate: [200, 100, 200]
        });
        
        notification.onclick = function() {
            window.focus();
            notification.close();
        };
    }
}

function testNotification() {
    if ('Notification' in window) {
        if (Notification.permission === 'granted') {
            sendNotification('MediSync Test', 'This is a test notification. Notifications are working!');
        } else if (Notification.permission === 'default') {
            Notification.requestPermission().then(permission => {
                if (permission === 'granted') {
                    sendNotification('MediSync Test', 'This is a test notification. Notifications are working!');
                } else {
                    alert('Please allow notifications in your browser to use this feature.');
                }
            });
        } else {
            alert('Notifications are blocked. Please enable them in your browser settings.');
        }
    } else {
        alert('Notifications are not supported in this browser.');
    }
}

function updateSOSButton() {
    const sosButton = document.getElementById('sosButton');
    const sosEnabled = document.getElementById('sosEnabled');
    
    if (currentPage === 'startup' || (sosEnabled && !sosEnabled.checked)) {
        sosButton.classList.add('hidden');
    } else {
        sosButton.classList.remove('hidden');
    }
}

function triggerSOS() {
    const sosSound = document.getElementById('soundAlerts')?.checked;
    
    if (sosSound) {
        playAlertSound();
    }
    
    const contacts = emergencyContacts.length > 0 ? 
        emergencyContacts.map(c => `${c.name} (${c.relation}): ${c.phone}`).join('\n') : 
        'No emergency contacts configured.';
    
    const response = confirm(
        `🚨 EMERGENCY SOS ACTIVATED 🚨\n\n` +
        `Emergency contacts:\n${contacts}\n\n` +
        `Do you want to call the first contact?`
    );
    
    if (response && emergencyContacts.length > 0) {
        window.location.href = `tel:${emergencyContacts[0].phone}`;
    } else if (emergencyContacts.length === 0) {
        alert('Please add emergency contacts in the Caregiver Dashboard.');
        navigateToPage('caregiver');
    }
    
    if (notificationsEnabled) {
        sendNotification('🚨 SOS Activated', 'Emergency assistance requested');
    }
}

function playSuccessSound() {
    try {
        const audioContext = new (window.AudioContext || window.webkitAudioContext)();
        
        const now = audioContext.currentTime;
        
        const osc1 = audioContext.createOscillator();
        const gain1 = audioContext.createGain();
        osc1.connect(gain1);
        gain1.connect(audioContext.destination);
        
        osc1.frequency.setValueAtTime(800, now);
        osc1.frequency.linearRampToValueAtTime(900, now + 0.1);
        gain1.gain.setValueAtTime(0.3, now);
        gain1.gain.exponentialRampToValueAtTime(0.01, now + 0.15);
        
        osc1.start(now);
        osc1.stop(now + 0.15);
        
        const osc2 = audioContext.createOscillator();
        const gain2 = audioContext.createGain();
        osc2.connect(gain2);
        gain2.connect(audioContext.destination);
        
        osc2.frequency.setValueAtTime(1200, now + 0.1);
        osc2.frequency.linearRampToValueAtTime(1300, now + 0.25);
        gain2.gain.setValueAtTime(0.3, now + 0.1);
        gain2.gain.exponentialRampToValueAtTime(0.01, now + 0.35);
        
        osc2.start(now + 0.1);
        osc2.stop(now + 0.35);
        
        console.log('✅ Success sound played');
    } catch (error) {
        console.warn('Success sound not available:', error);
    }
}

function playAlertSound() {
    const audioContext = new (window.AudioContext || window.webkitAudioContext)();
    const oscillator = audioContext.createOscillator();
    const gainNode = audioContext.createGain();
    
    oscillator.connect(gainNode);
    gainNode.connect(audioContext.destination);
    
    oscillator.frequency.value = 800;
    oscillator.type = 'sine';
    
    gainNode.gain.setValueAtTime(0.3, audioContext.currentTime);
    gainNode.gain.exponentialRampToValueAtTime(0.01, audioContext.currentTime + 0.5);
    
    oscillator.start(audioContext.currentTime);
    oscillator.stop(audioContext.currentTime + 0.5);
}

function playDispenseSound() {
    try {
        const audioContext = new (window.AudioContext || window.webkitAudioContext)();
        const oscillator = audioContext.createOscillator();
        const gainNode = audioContext.createGain();
        
        oscillator.connect(gainNode);
        gainNode.connect(audioContext.destination);
        
        const now = audioContext.currentTime;
        
        oscillator.frequency.setValueAtTime(600, now);
        gainNode.gain.setValueAtTime(0.2, now);
        
        oscillator.frequency.linearRampToValueAtTime(800, now + 0.1);
        gainNode.gain.linearRampToValueAtTime(0, now + 0.1);
        
        oscillator.frequency.setValueAtTime(600, now + 0.15);
        gainNode.gain.setValueAtTime(0.2, now + 0.15);
        
        oscillator.frequency.linearRampToValueAtTime(800, now + 0.25);
        gainNode.gain.linearRampToValueAtTime(0, now + 0.25);
        
        oscillator.start(now);
        oscillator.stop(now + 0.25);
        
    } catch (error) {
        console.warn('Audio playback not available:', error);
    }
}

function playWelcomeSound() {
    if (!document.getElementById('soundAlerts')?.checked) return;
    
    try {
        const ctx = initAudioContext();
        
        if (ctx.state === 'suspended') {
            ctx.resume().then(() => {
                playWelcomeSoundInternal(ctx);
            }).catch(e => console.log('Audio resume failed:', e));
        } else {
            playWelcomeSoundInternal(ctx);
        }
    } catch (error) {
        console.warn('Welcome sound not available:', error);
    }
}

function playStartSound() {
    if (!document.getElementById('soundAlerts')?.checked) return;
    
    try {
        const ctx = initAudioContext();
        
        if (ctx.state === 'suspended') {
            ctx.resume().then(() => {
                playStartSoundInternal(ctx);
            }).catch(e => console.log('Audio resume failed:', e));
        } else {
            playStartSoundInternal(ctx);
        }
    } catch (error) {
        console.warn('Start sound not available:', error);
    }
}

// ==================== THEME TOGGLE SOUND ====================

function playThemeToggleSound() {
    if (!document.getElementById('soundAlerts')?.checked) return;
    
    try {
        const ctx = initAudioContext();
        
        if (ctx.state === 'suspended') {
            ctx.resume().then(() => {
                playThemeToggleSoundInternal(ctx);
            }).catch(e => console.log('Audio resume failed:', e));
        } else {
            playThemeToggleSoundInternal(ctx);
        }
    } catch (error) {
        console.warn('Theme toggle sound not available:', error);
    }
}

function playThemeToggleSoundInternal(audioContext) {
    const oscillator = audioContext.createOscillator();
    const gainNode = audioContext.createGain();
    
    oscillator.connect(gainNode);
    gainNode.connect(audioContext.destination);
    
    const now = audioContext.currentTime;
    
    if (isDarkMode) {
        // Dark mode: descending tone (night time)
        oscillator.frequency.setValueAtTime(900, now);
        oscillator.frequency.linearRampToValueAtTime(600, now + 0.15);
    } else {
        // Light mode: ascending tone (sunrise)
        oscillator.frequency.setValueAtTime(600, now);
        oscillator.frequency.linearRampToValueAtTime(900, now + 0.15);
    }
    
    gainNode.gain.setValueAtTime(0.2, now);
    gainNode.gain.linearRampToValueAtTime(0, now + 0.15);
    
    oscillator.start(now);
    oscillator.stop(now + 0.15);
}

function playWelcomeSoundInternal(audioContext) {
    const oscillator = audioContext.createOscillator();
    const gainNode = audioContext.createGain();
    
    oscillator.connect(gainNode);
    gainNode.connect(audioContext.destination);
    
    const now = audioContext.currentTime;
    
    oscillator.frequency.setValueAtTime(523.25, now);
    gainNode.gain.setValueAtTime(0.3, now);
    gainNode.gain.linearRampToValueAtTime(0, now + 0.15);
    
    oscillator.frequency.setValueAtTime(659.25, now + 0.15);
    gainNode.gain.setValueAtTime(0.3, now + 0.15);
    gainNode.gain.linearRampToValueAtTime(0, now + 0.3);
    
    oscillator.frequency.setValueAtTime(783.99, now + 0.3);
    gainNode.gain.setValueAtTime(0.3, now + 0.3);
    gainNode.gain.linearRampToValueAtTime(0, now + 0.5);
    
    oscillator.start(now);
    oscillator.stop(now + 0.5);
}

function playSaveSound() {
    if (!document.getElementById('soundAlerts')?.checked) return;
    
    try {
        const ctx = initAudioContext();
        
        if (ctx.state === 'suspended') {
            ctx.resume().then(() => {
                playSaveSoundInternal(ctx);
            }).catch(e => console.log('Audio resume failed:', e));
        } else {
            playSaveSoundInternal(ctx);
        }
    } catch (error) {
        console.warn('Save sound not available:', error);
    }
}

function playSaveSoundInternal(audioContext) {
    const now = audioContext.currentTime;
    
    // First note (C)
    const osc1 = audioContext.createOscillator();
    const gain1 = audioContext.createGain();
    osc1.connect(gain1);
    gain1.connect(audioContext.destination);
    
    osc1.frequency.setValueAtTime(523.25, now);
    gain1.gain.setValueAtTime(0.2, now);
    gain1.gain.exponentialRampToValueAtTime(0.01, now + 0.15);
    
    osc1.start(now);
    osc1.stop(now + 0.15);
    
    // Second note (E)
    const osc2 = audioContext.createOscillator();
    const gain2 = audioContext.createGain();
    osc2.connect(gain2);
    gain2.connect(audioContext.destination);
    
    osc2.frequency.setValueAtTime(659.25, now + 0.1);
    gain2.gain.setValueAtTime(0.2, now + 0.1);
    gain2.gain.exponentialRampToValueAtTime(0.01, now + 0.25);
    
    osc2.start(now + 0.1);
    osc2.stop(now + 0.25);
    
    // Third note (G) - completion chord
    const osc3 = audioContext.createOscillator();
    const gain3 = audioContext.createGain();
    osc3.connect(gain3);
    gain3.connect(audioContext.destination);
    
    osc3.frequency.setValueAtTime(783.99, now + 0.2);
    gain3.gain.setValueAtTime(0.25, now + 0.2);
    gain3.gain.exponentialRampToValueAtTime(0.01, now + 0.45);
    
    osc3.start(now + 0.2);
    osc3.stop(now + 0.45);
}

function playDeleteSound() {
    if (!document.getElementById('soundAlerts')?.checked) return;
    
    try {
        const ctx = initAudioContext();
        
        if (ctx.state === 'suspended') {
            ctx.resume().then(() => {
                playDeleteSoundInternal(ctx);
            }).catch(e => console.log('Audio resume failed:', e));
        } else {
            playDeleteSoundInternal(ctx);
        }
    } catch (error) {
        console.warn('Delete sound not available:', error);
    }
}

function playDeleteSoundInternal(audioContext) {
    const now = audioContext.currentTime;
    
    // Descending tone (deletion/removal sound)
    const osc = audioContext.createOscillator();
    const gain = audioContext.createGain();
    osc.connect(gain);
    gain.connect(audioContext.destination);
    
    osc.frequency.setValueAtTime(600, now);
    osc.frequency.exponentialRampToValueAtTime(200, now + 0.3);
    
    gain.gain.setValueAtTime(0.2, now);
    gain.gain.exponentialRampToValueAtTime(0.01, now + 0.3);
    
    osc.start(now);
    osc.stop(now + 0.3);
}

function playRefillSound() {
    if (!document.getElementById('soundAlerts')?.checked) return;
    
    try {
        const ctx = initAudioContext();
        
        if (ctx.state === 'suspended') {
            ctx.resume().then(() => {
                playRefillSoundInternal(ctx);
            }).catch(e => console.log('Audio resume failed:', e));
        } else {
            playRefillSoundInternal(ctx);
        }
    } catch (error) {
        console.warn('Refill sound not available:', error);
    }
}

function playRefillSoundInternal(audioContext) {
    const now = audioContext.currentTime;
    
    // Upward arpeggio (filling up sound)
    const notes = [523.25, 659.25, 783.99]; // C, E, G
    
    notes.forEach((freq, index) => {
        const osc = audioContext.createOscillator();
        const gain = audioContext.createGain();
        osc.connect(gain);
        gain.connect(audioContext.destination);
        
        const startTime = now + (index * 0.08);
        osc.frequency.setValueAtTime(freq, startTime);
        gain.gain.setValueAtTime(0.15, startTime);
        gain.gain.exponentialRampToValueAtTime(0.01, startTime + 0.2);
        
        osc.start(startTime);
        osc.stop(startTime + 0.2);
    });
}

function playErrorSound() {
    if (!document.getElementById('soundAlerts')?.checked) return;
    
    try {
        const ctx = initAudioContext();
        
        if (ctx.state === 'suspended') {
            ctx.resume().then(() => {
                playErrorSoundInternal(ctx);
            }).catch(e => console.log('Audio resume failed:', e));
        } else {
            playErrorSoundInternal(ctx);
        }
    } catch (error) {
        console.warn('Error sound not available:', error);
    }
}

function playErrorSoundInternal(audioContext) {
    const now = audioContext.currentTime;
    
    // Two harsh tones (error sound)
    const osc1 = audioContext.createOscillator();
    const gain1 = audioContext.createGain();
    osc1.connect(gain1);
    gain1.connect(audioContext.destination);
    
    osc1.frequency.setValueAtTime(400, now);
    gain1.gain.setValueAtTime(0.2, now);
    gain1.gain.exponentialRampToValueAtTime(0.01, now + 0.15);
    
    osc1.start(now);
    osc1.stop(now + 0.15);
    
    const osc2 = audioContext.createOscillator();
    const gain2 = audioContext.createGain();
    osc2.connect(gain2);
    gain2.connect(audioContext.destination);
    
    osc2.frequency.setValueAtTime(350, now + 0.15);
    gain2.gain.setValueAtTime(0.2, now + 0.15);
    gain2.gain.exponentialRampToValueAtValue(0.01, now + 0.3);
    
    osc2.start(now + 0.15);
    osc2.stop(now + 0.3);
}

function playClickSound() {
    if (!document.getElementById('soundAlerts')?.checked) return;
    
    try {
        const ctx = initAudioContext();
        
        if (ctx.state === 'suspended') {
            ctx.resume().then(() => {
                playClickSoundInternal(ctx);
            }).catch(e => console.log('Audio resume failed:', e));
        } else {
            playClickSoundInternal(ctx);
        }
    } catch (error) {
        console.warn('Click sound not available:', error);
    }
}

function playClickSoundInternal(audioContext) {
    const now = audioContext.currentTime;
    
    // Quick click/tap sound
    const osc = audioContext.createOscillator();
    const gain = audioContext.createGain();
    osc.connect(gain);
    gain.connect(audioContext.destination);
    
    osc.frequency.setValueAtTime(800, now);
    gain.gain.setValueAtTime(0.15, now);
    gain.gain.exponentialRampToValueAtTime(0.01, now + 0.05);
    
    osc.start(now);
    osc.stop(now + 0.05);
}


function debugCountdownTimer() {
    console.log('\n========== 🔍 DEBUG: Countdown Timer ==========');
    console.log('Cached Pill:', cachedNextPill);
    
    const allPills = calculateUpcomingPills();
    console.log('Total upcoming pills:', allPills.length);
    
    if (allPills.length > 0) {
        console.log('Next 3 pills:');
        allPills.slice(0, 3).forEach((p, i) => {
            const now = new Date();
            const diff = p.datetime - now;
            console.log(`  [${i}] ${p.medicine} (Container ${p.container})`);
            console.log(`      Time: ${p.time} | In ${Math.floor(diff / 1000)}s`);
        });
    }
    
    console.log('==========================================\n');
}

const dispenseBtnStyles = `
.dispense-btn.enabled {
    background: linear-gradient(135deg, var(--success-color), #10b981);
    box-shadow: 0 0 12px rgba(16, 185, 129, 0.5);
    animation: glow 2s ease-in-out infinite;
}

.dispense-btn.enabled:active {
    animation: none;
    box-shadow: 0 0 8px rgba(16, 185, 129, 0.3);
    transform: scale(0.98);
}

@keyframes glow {
    0%, 100% {
        box-shadow: 0 0 12px rgba(16, 185, 129, 0.5);
    }
    50% {
        box-shadow: 0 0 20px rgba(16, 185, 129, 0.8);
    }
}

.dispense-btn.dispensing {
    pointer-events: none;
}
`;

if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', () => {
        const styleSheet = document.createElement('style');
        styleSheet.textContent = dispenseBtnStyles;
        document.head.appendChild(styleSheet);
    });
} else {
    const styleSheet = document.createElement('style');
    styleSheet.textContent = dispenseBtnStyles;
    document.head.appendChild(styleSheet);
}

function toggleAccordion(header) {
    const body = header.nextElementSibling;
    const isActive = header.classList.contains('active');
    
    document.querySelectorAll('.accordion-header').forEach(h => {
        if (h !== header) {
            h.classList.remove('active');
            h.nextElementSibling.classList.remove('show');
        }
    });

    if (isActive) {
        header.classList.remove('active');
        body.classList.remove('show');
    } else {
        header.classList.add('active');
        body.classList.add('show');
    }
}

window.addEventListener('DOMContentLoaded', init);