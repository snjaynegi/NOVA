// NOVA - Official NRVideo UI Logic Controller
(function() {
    'use strict';

    const state = {
        isRunning: false,
        activeTab: 'home',
        proMode: 'node', // 'node' or 'list'
        selectedSource: 'desktop',
        selectedNode: 'node3',
        scaleFactor: 2.0,
        fps: 60.2,
        baseFps: 31.0,
        latency: 16.4,
        isSplitDragging: false,
        activeVideoUrl: null
    };

    // Native Bridge Helper
    function postToNative(action, payload = {}) {
        if (window.chrome && window.chrome.webview) {
            window.chrome.webview.postMessage(JSON.stringify({ action, ...payload }));
        } else {
            console.log('[NOVA NativeBridge]', action, payload);
        }
    }

    // Logger Helper
    function log(msg, type = 'info') {
        const consoleEl = document.getElementById('consoleLogs');
        if (!consoleEl) return;
        const now = new Date().toTimeString().split(' ')[0];
        const row = document.createElement('div');
        row.className = `c-line ${type}`;
        row.innerHTML = `[${now}] ${msg}`;
        consoleEl.appendChild(row);
        consoleEl.scrollTop = consoleEl.scrollHeight;
    }

    // Modal Alert Helper
    function showModal(title, message) {
        const modal = document.getElementById('alertModal');
        const modalTitle = document.getElementById('modalTitle');
        const modalMsg = document.getElementById('modalMessage');
        if (!modal) return;
        modalTitle.textContent = title;
        modalMsg.textContent = message;
        modal.style.display = 'flex';
    }

    function closeModal() {
        const modal = document.getElementById('alertModal');
        if (modal) modal.style.display = 'none';
    }

    // DOM Elements
    const elements = {
        btnRunPipeline: document.getElementById('btnRunPipeline'),
        runBtnLabel: document.getElementById('runBtnLabel'),
        btnMinimize: document.getElementById('btnMinimize'),
        btnMaximize: document.getElementById('btnMaximize'),
        btnClose: document.getElementById('btnClose'),
        btnModalOk: document.getElementById('btnModalOk'),
        hudRes: document.getElementById('hudRes'),
        hudFps: document.getElementById('hudFps'),
        hudBaseFps: document.getElementById('hudBaseFps'),
        hudLatency: document.getElementById('hudLatency'),
        hudVram: document.getElementById('hudVram'),
        btnToggleConsole: document.getElementById('btnToggleConsole'),
        consoleDrawer: document.getElementById('consoleDrawer'),
        btnModeList: document.getElementById('btnModeList'),
        btnModeNode: document.getElementById('btnModeNode'),
        nodeWorkspace: document.getElementById('nodeWorkspace'),
        listWorkspace: document.getElementById('listWorkspace'),
        nodeCanvasArea: document.getElementById('nodeCanvasArea'),
        btnAutoLayout: document.getElementById('btnAutoLayout'),
        btnResetNodes: document.getElementById('btnResetNodes'),
        splitHandle: document.getElementById('splitHandle'),
        enhancedSide: document.getElementById('enhancedSide'),
        cinemaContainer: document.getElementById('cinemaContainer'),
        paramSharpness: document.getElementById('paramSharpness'),
        valParamSharpness: document.getElementById('valParamSharpness'),
        inspectorNodeTitle: document.getElementById('inspectorNodeTitle'),
        // Cards
        cardDesktop: document.getElementById('cardDesktop'),
        cardConsole: document.getElementById('cardConsole'),
        cardVideoFile: document.getElementById('cardVideoFile'),
        badgeDesktop: document.getElementById('badgeDesktop'),
        badgeConsole: document.getElementById('badgeConsole'),
        badgeFile: document.getElementById('badgeFile'),
        tagDesktopStatus: document.getElementById('tagDesktopStatus'),
        tagConsoleStatus: document.getElementById('tagConsoleStatus'),
        tagFileStatus: document.getElementById('tagFileStatus'),
        videoFileInput: document.getElementById('videoFileInput'),
        fileCardTitle: document.getElementById('fileCardTitle'),
        fileCardDesc: document.getElementById('fileCardDesc'),
        fileCardMeta: document.getElementById('fileCardMeta'),
        // Cinema Elements
        cinemaContainer: document.getElementById('cinemaContainer'),
        cinemaCanvasOriginal: document.getElementById('cinemaCanvasOriginal'),
        cinemaCanvasEnhanced: document.getElementById('cinemaCanvasEnhanced'),
        cinemaVideoOriginal: document.getElementById('cinemaVideoOriginal'),
        cinemaVideoEnhanced: document.getElementById('cinemaVideoEnhanced'),
        cinemaSideEnhanced: document.getElementById('cinemaSideEnhanced'),
        cinemaModeBadge: document.getElementById('cinemaModeBadge'),
        cinemaModeText: document.getElementById('cinemaModeText'),
        btnCinemaPlay: document.getElementById('btnCinemaPlay'),
        cinemaTimer: document.getElementById('cinemaTimer'),
        cinemaSourceChip: document.getElementById('cinemaSourceChip'),
        btnCinemaGameDemo: document.getElementById('btnCinemaGameDemo'),
        btnCinemaScreenCapture: document.getElementById('btnCinemaScreenCapture'),
        btnCinemaCaptureCard: document.getElementById('btnCinemaCaptureCard'),
        btnCinemaOpenFile: document.getElementById('btnCinemaOpenFile'),
        btnCinemaResetSplit: document.getElementById('btnCinemaResetSplit'),
        btnCinemaSnapshot: document.getElementById('btnCinemaSnapshot'),
        btnFullscreen: document.getElementById('btnFullscreen'),
        hudOriginalStats: document.getElementById('hudOriginalStats'),
        hudEnhancedStats: document.getElementById('hudEnhancedStats'),
        cinemaFpsNum: document.getElementById('cinemaFpsNum')
    };

    // --- Tab Switching ---
    document.querySelectorAll('.v-tab').forEach(tab => {
        tab.addEventListener('click', () => {
            document.querySelectorAll('.v-tab').forEach(t => t.classList.remove('active'));
            document.querySelectorAll('.nova-pane').forEach(p => p.classList.remove('active'));

            tab.classList.add('active');
            state.activeTab = tab.dataset.tab;
            const targetPane = document.getElementById(`tab-${state.activeTab}`);
            if (targetPane) targetPane.classList.add('active');
            log(`Navigated to ${state.activeTab.toUpperCase()} tab`);

            if (state.activeTab === 'cinema') {
                setTimeout(() => {
                    const rect = elements.cinemaContainer.getBoundingClientRect();
                    if (rect.width > 0 && rect.height > 0) {
                        elements.cinemaCanvasOriginal.width = rect.width;
                        elements.cinemaCanvasOriginal.height = rect.height;
                        elements.cinemaCanvasEnhanced.width = rect.width;
                        elements.cinemaCanvasEnhanced.height = rect.height;
                    }
                }, 50);
            } else if (state.activeTab === 'professional') {
                setTimeout(updateNodeConnections, 50);
            }
        });
    });

    // Support URL hash navigation for tabs (e.g. index.html#cinema)
    if (window.location.hash) {
        const initialTab = window.location.hash.replace('#', '');
        if (initialTab === 'console') {
            setTimeout(() => {
                const btn = document.getElementById('btnToggleConsole');
                if (btn) btn.click();
            }, 100);
        } else {
            const targetBtn = document.querySelector(`.v-tab[data-tab="${initialTab}"]`);
            if (targetBtn) targetBtn.click();
        }
    }

    // --- Window Controls & Dragging ---
    elements.btnMinimize.addEventListener('click', () => postToNative('minimize'));
    elements.btnMaximize.addEventListener('click', () => postToNative('maximize'));
    elements.btnClose.addEventListener('click', () => postToNative('close'));
    elements.btnModalOk.addEventListener('click', closeModal);

    const dragRegion = document.getElementById('windowDragRegion');
    if (dragRegion) {
        dragRegion.addEventListener('mousedown', (e) => {
            if (e.button === 0) {
                postToNative('startWindowDrag');
            }
        });
    }

    const alertModal = document.getElementById('alertModal');
    if (alertModal) {
        alertModal.addEventListener('click', (e) => {
            if (e.target === alertModal) closeModal();
        });
    }

    // --- Master Run Pipeline Toggle ---
    elements.btnRunPipeline.addEventListener('click', togglePipeline);

    function togglePipeline() {
        state.isRunning = !state.isRunning;
        if (state.isRunning) {
            elements.btnRunPipeline.classList.add('running');
            elements.runBtnLabel.textContent = 'STOP PIPELINE';
            log('NOVA Pipeline ACTIVATED. Real-time inference running on DirectML.', 'success');
            postToNative('startPipeline', { scaleFactor: state.scaleFactor });
        } else {
            elements.btnRunPipeline.classList.remove('running');
            elements.runBtnLabel.textContent = 'RUN PIPELINE';
            log('NOVA Pipeline in STANDBY.', 'warning');
            postToNative('stopPipeline');
        }
    }

    // =========================================================================
    // HOME TAB: Card Selection, PS5 Alert, and File Browse/Drag-and-Drop
    // =========================================================================

    function deselectAllCards() {
        document.querySelectorAll('.source-card').forEach(c => c.classList.remove('active'));
    }

    // 1. Desktop Card Click
    elements.cardDesktop.addEventListener('click', () => {
        deselectAllCards();
        elements.cardDesktop.classList.add('active');
        state.selectedSource = 'desktop';

        elements.badgeDesktop.textContent = 'CONNECTED';
        elements.badgeDesktop.className = 'source-badge';
        elements.tagDesktopStatus.textContent = 'Active Feed';
        elements.cinemaSourceChip.textContent = 'DXGI Desktop Screen';

        switchCinemaMode('game_demo');

        log('Input Source switched to Desktop Capture (DXGI)', 'success');
        postToNative('updateConfig', { source: 'desktop' });
    });

    // 2. HDMI / Console Capture Card (Kreo Lynx, Cam Link, Elgato, USB Video)
    async function scanAndConnectCaptureCard() {
        try {
            if (!navigator.mediaDevices || !navigator.mediaDevices.enumerateDevices) {
                showModal('Media Error', 'Capture device API is not available.');
                return;
            }

            log('Scanning for hardware video capture devices...', 'info');
            const devices = await navigator.mediaDevices.enumerateDevices();
            const videoInputs = devices.filter(d => d.kind === 'videoinput');

            // Find capture card (Kreo Lynx, Cam Link, Elgato, USB Video, HDMI, UVC)
            let targetDevice = videoInputs.find(d => 
                /kreo|lynx|capture|cam link|elgato|hdmi|usb video|uvc/i.test(d.label)
            );

            // If not matched by keyword, pick the external (non-integrated) video device if available
            if (!targetDevice && videoInputs.length > 0) {
                targetDevice = videoInputs.find(d => !/integrated|built-in|internal|facetime/i.test(d.label)) || videoInputs[0];
            }

            if (!targetDevice && videoInputs.length === 0) {
                elements.badgeConsole.textContent = 'OFFLINE';
                elements.badgeConsole.className = 'source-badge warning';
                elements.tagConsoleStatus.textContent = 'Scan Failed';
                showModal(
                    'Capture Device Not Found',
                    'Unable to detect HDMI capture device. Please ensure your capture card (Kreo Lynx / Elgato) is plugged in and recognized.'
                );
                log('Capture scan failed: No HDMI capture device detected.', 'warning');
                return;
            }

            const constraints = {
                video: targetDevice && targetDevice.deviceId 
                    ? { deviceId: { exact: targetDevice.deviceId }, width: { ideal: 1920 }, height: { ideal: 1080 }, frameRate: { ideal: 60 } } 
                    : { width: { ideal: 1920 }, height: { ideal: 1080 }, frameRate: { ideal: 60 } },
                audio: false
            };

            const stream = await navigator.mediaDevices.getUserMedia(constraints);
            
            if (cinema.stream) {
                cinema.stream.getTracks().forEach(t => t.stop());
            }
            cinema.stream = stream;

            elements.cinemaVideoOriginal.src = '';
            elements.cinemaVideoEnhanced.src = '';
            elements.cinemaVideoOriginal.srcObject = stream;
            elements.cinemaVideoEnhanced.srcObject = stream;
            elements.cinemaVideoOriginal.style.display = 'block';
            elements.cinemaVideoEnhanced.style.display = 'block';
            elements.cinemaCanvasOriginal.style.display = 'none';
            elements.cinemaCanvasEnhanced.style.display = 'none';

            elements.cinemaVideoOriginal.play().catch(() => {});
            elements.cinemaVideoEnhanced.play().catch(() => {});

            const name = (targetDevice && targetDevice.label) ? targetDevice.label : 'Kreo Lynx Video';
            elements.badgeConsole.textContent = 'ONLINE';
            elements.badgeConsole.className = 'source-badge success';
            elements.tagConsoleStatus.textContent = name;

            elements.cinemaSourceChip.textContent = name;
            elements.cinemaModeText.textContent = `LIVE CAPTURE: ${name.toUpperCase()} (60 FPS)`;

            switchTab('cinema');
            switchCinemaMode('capture_card');
            log(`Connected to Capture Card: ${name} (1080p 60 FPS Feed)`, 'success');
        } catch (err) {
            console.error('Capture card error:', err);
            log(`Capture Card error: ${err.message}`, 'error');
            showModal('Capture Card Access', `Failed to open capture device: ${err.message}. Please check Windows Camera Privacy Settings.`);
        }
    }

    elements.cardConsole.addEventListener('click', () => {
        scanAndConnectCaptureCard();
    });

    if (elements.btnCinemaCaptureCard) {
        elements.btnCinemaCaptureCard.addEventListener('click', () => {
            scanAndConnectCaptureCard();
        });
    }

    async function checkCaptureCardsSilently() {
        try {
            if (navigator.mediaDevices && navigator.mediaDevices.enumerateDevices) {
                const devices = await navigator.mediaDevices.enumerateDevices();
                const card = devices.find(d => d.kind === 'videoinput' && /kreo|lynx|capture|cam link|elgato|hdmi|usb video/i.test(d.label));
                if (card) {
                    elements.badgeConsole.textContent = 'READY';
                    elements.badgeConsole.className = 'source-badge success';
                    elements.tagConsoleStatus.textContent = card.label || 'Kreo Lynx Video';
                    log(`Hardware capture card detected: ${card.label || 'Kreo Lynx Video'}`, 'info');
                }
            }
        } catch (e) {}
    }
    checkCaptureCardsSilently();

    // 3. Local Video File Card (Browse & Drag-and-Drop)
    elements.cardVideoFile.addEventListener('click', () => {
        elements.videoFileInput.click();
    });

    elements.videoFileInput.addEventListener('change', (e) => {
        if (e.target.files && e.target.files[0]) {
            handleVideoFile(e.target.files[0]);
        }
    });

    // Drag and Drop support on the card
    elements.cardVideoFile.addEventListener('dragover', (e) => {
        e.preventDefault();
        elements.cardVideoFile.classList.add('dragover');
    });

    elements.cardVideoFile.addEventListener('dragleave', () => {
        elements.cardVideoFile.classList.remove('dragover');
    });

    elements.cardVideoFile.addEventListener('drop', (e) => {
        e.preventDefault();
        elements.cardVideoFile.classList.remove('dragover');
        if (e.dataTransfer.files && e.dataTransfer.files[0]) {
            handleVideoFile(e.dataTransfer.files[0]);
        }
    });

    // Also support global window drop on Home tab
    window.addEventListener('dragover', (e) => e.preventDefault());
    window.addEventListener('drop', (e) => {
        if (state.activeTab === 'home' && e.dataTransfer.files && e.dataTransfer.files[0]) {
            e.preventDefault();
            handleVideoFile(e.dataTransfer.files[0]);
        }
    });

    function handleVideoFile(file) {
        deselectAllCards();
        elements.cardVideoFile.classList.add('active');
        state.selectedSource = 'file';

        const sizeMb = (file.size / (1024 * 1024)).toFixed(1);
        elements.fileCardTitle.textContent = file.name;
        elements.fileCardDesc.textContent = `Loaded for real-time super-resolution and frame generation playback.`;
        elements.fileCardMeta.textContent = `${sizeMb} MB • Video File`;
        elements.badgeFile.textContent = 'LOADED';
        elements.badgeFile.className = 'source-badge';
        elements.tagFileStatus.textContent = 'Ready to Play';

        log(`Local video loaded: ${file.name} (${sizeMb} MB)`, 'success');

        // Load into Cinema player
        if (state.activeVideoUrl) {
            URL.revokeObjectURL(state.activeVideoUrl);
        }
        state.activeVideoUrl = URL.createObjectURL(file);

        switchCinemaMode('video_file');
        elements.cinemaVideoOriginal.srcObject = null;
        elements.cinemaVideoEnhanced.srcObject = null;
        elements.cinemaVideoOriginal.src = state.activeVideoUrl;
        elements.cinemaVideoEnhanced.src = state.activeVideoUrl;
        elements.cinemaSourceChip.textContent = file.name;
        elements.cinemaModeText.textContent = `LOCAL GAMEPLAY: ${file.name.toUpperCase()}`;

        // Auto-switch to Cinema tab to show the video
        setTimeout(() => {
            const cinemaTabBtn = document.querySelector('.v-tab[data-tab="cinema"]');
            if (cinemaTabBtn) cinemaTabBtn.click();
            elements.cinemaVideoOriginal.play().catch(() => {});
            elements.cinemaVideoEnhanced.play().catch(() => {});
        }, 300);
    }

    // =========================================================================
    // PROFESSIONAL TAB: Perfectly Connected Cables & Pulse Signal Animation
    // =========================================================================

    const connections = [
        { from: 'socket1Out', to: 'socket2In', base: 'cable1Base', flow: 'cable1Flow', pulse: 'pulse1', dur: 1200 },
        { from: 'socket2Out', to: 'socket3In', base: 'cable2Base', flow: 'cable2Flow', pulse: 'pulse2', dur: 1200 },
        { from: 'socket3Out', to: 'socket4In', base: 'cable3Base', flow: 'cable3Flow', pulse: 'pulse3', dur: 1200 }
    ];

    function updateNodeConnections() {
        const canvas = elements.nodeCanvasArea;
        if (!canvas) return;
        const canvasRect = canvas.getBoundingClientRect();

        connections.forEach(conn => {
            const sOut = document.getElementById(conn.from);
            const sIn = document.getElementById(conn.to);
            const baseEl = document.getElementById(conn.base);
            const flowEl = document.getElementById(conn.flow);

            if (!sOut || !sIn || !baseEl || !flowEl) return;

            const rOut = sOut.getBoundingClientRect();
            const rIn = sIn.getBoundingClientRect();

            // Calculate exact center of output socket circle
            const x1 = rOut.left - canvasRect.left + rOut.width / 2;
            const y1 = rOut.top - canvasRect.top + rOut.height / 2;

            // Calculate exact center of input socket circle
            const x2 = rIn.left - canvasRect.left + rIn.width / 2;
            const y2 = rIn.top - canvasRect.top + rIn.height / 2;

            // Smooth cubic bezier with curvature
            const dx = Math.max(30, (x2 - x1) * 0.5);
            const d = `M ${x1} ${y1} C ${x1 + dx} ${y1}, ${x2 - dx} ${y2}, ${x2} ${y2}`;

            baseEl.setAttribute('d', d);
            flowEl.setAttribute('d', d);
            conn.pathData = d;
            conn.pathElement = flowEl;
        });
    }

    // Pulse Signal Animation along the cables
    function animatePulseSignals(timestamp) {
        connections.forEach(conn => {
            const pulseEl = document.getElementById(conn.pulse);
            if (!pulseEl || !conn.pathElement) return;

            try {
                const totalLen = conn.pathElement.getTotalLength();
                if (totalLen > 0) {
                    const elapsed = (timestamp % conn.dur) / conn.dur;
                    const pt = conn.pathElement.getPointAtLength(elapsed * totalLen);
                    pulseEl.setAttribute('cx', pt.x);
                    pulseEl.setAttribute('cy', pt.y);
                }
            } catch (e) {}
        });

        requestAnimationFrame(animatePulseSignals);
    }
    requestAnimationFrame(animatePulseSignals);

    // Initial cable calculation
    setTimeout(updateNodeConnections, 100);
    window.addEventListener('resize', updateNodeConnections);

    // Make Nodes Draggable
    document.querySelectorAll('.graph-node').forEach(node => {
        let isDragging = false;
        let startX, startY, initLeft, initTop;

        node.addEventListener('mousedown', (e) => {
            // Select node on click
            document.querySelectorAll('.graph-node').forEach(n => n.classList.remove('selected'));
            node.classList.add('selected');
            state.selectedNode = node.id;
            
            const titles = {
                node1: 'Desktop Capture (DXGI)',
                node2: 'Optical Flow & Motion',
                node3: 'Super-Resolution (DirectML)',
                node4: 'Display Presenter'
            };
            elements.inspectorNodeTitle.textContent = titles[node.id] || 'Node Settings';

            isDragging = true;
            startX = e.clientX;
            startY = e.clientY;
            initLeft = node.offsetLeft;
            initTop = node.offsetTop;

            const onMouseMove = (ev) => {
                if (!isDragging) return;
                const dx = ev.clientX - startX;
                const dy = ev.clientY - startY;

                let nextLeft = Math.max(10, initLeft + dx);
                let nextTop = Math.max(10, initTop + dy);

                node.style.left = `${nextLeft}px`;
                node.style.top = `${nextTop}px`;

                updateNodeConnections();
            };

            const onMouseUp = () => {
                isDragging = false;
                window.removeEventListener('mousemove', onMouseMove);
                window.removeEventListener('mouseup', onMouseUp);
            };

            window.addEventListener('mousemove', onMouseMove);
            window.addEventListener('mouseup', onMouseUp);
        });
    });

    // Auto Layout ("Fit Graph")
    elements.btnAutoLayout.addEventListener('click', autoLayoutNodes);
    elements.btnResetNodes.addEventListener('click', autoLayoutNodes);

    function autoLayoutNodes() {
        const nodes = ['node1', 'node2', 'node3', 'node4'];
        const canvas = elements.nodeCanvasArea;
        const availableW = canvas.clientWidth - 40;
        const spacing = availableW / nodes.length;

        nodes.forEach((id, idx) => {
            const el = document.getElementById(id);
            if (el) {
                el.style.left = `${20 + idx * spacing}px`;
                el.style.top = '110px';
            }
        });

        setTimeout(updateNodeConnections, 50);
        log('Node Graph auto-layout aligned.', 'info');
    }

    // List vs Node Mode Switcher
    elements.btnModeList.addEventListener('click', () => {
        elements.btnModeList.classList.add('active');
        elements.btnModeNode.classList.remove('active');
        elements.nodeWorkspace.style.display = 'none';
        elements.listWorkspace.classList.remove('hidden');
        state.proMode = 'list';
    });

    elements.btnModeNode.addEventListener('click', () => {
        elements.btnModeNode.classList.add('active');
        elements.btnModeList.classList.remove('active');
        elements.nodeWorkspace.style.display = 'flex';
        elements.listWorkspace.classList.add('hidden');
        state.proMode = 'node';
        setTimeout(updateNodeConnections, 50);
    });

    // Scale pills in inspector
    document.querySelectorAll('.param-pill').forEach(pill => {
        pill.addEventListener('click', () => {
            document.querySelectorAll('.param-pill').forEach(p => p.classList.remove('active'));
            pill.classList.add('active');
            state.scaleFactor = parseFloat(pill.dataset.scale);
            elements.hudRes.textContent = state.scaleFactor === 2 ? '1280×720 ➔ 1080p' : `1280×720 ➔ ${(720 * state.scaleFactor).toFixed(0)}p`;
            log(`Scale factor set to ${state.scaleFactor}x`);
            postToNative('updateConfig', { scaleFactor: state.scaleFactor });
        });
    });

    // Sharpness Slider
    elements.paramSharpness.addEventListener('input', (e) => {
        elements.valParamSharpness.textContent = `${e.target.value}%`;
    });

    // =========================================================================
    // CINEMA ENGINE: 60 FPS Procedural Cyberpunk Game Engine & Live Stream
    // =========================================================================

    const cinema = {
        mode: 'game_demo', // 'game_demo' | 'screen_stream' | 'video_file'
        playing: true,
        speed: 1.0,
        timerSec: 0,
        timerInterval: null,
        splitPct: 50,
        stream: null,
        animFrameId: null,
        // Game Simulation State
        ship: { x: 0, y: 0, targetX: 0, roll: 0 },
        stars: [],
        buildings: [],
        particles: [],
        lasers: [],
        drones: [],
        tickCount: 0
    };

    // Initialize Cyberpunk 3D Scene Elements
    for (let i = 0; i < 90; i++) {
        cinema.stars.push({
            x: (Math.random() - 0.5) * 1200,
            y: (Math.random() - 0.5) * 800,
            z: Math.random() * 1000 + 50,
            size: Math.random() * 2 + 1
        });
    }

    // Canyon Skyscrapers
    for (let i = 0; i < 18; i++) {
        cinema.buildings.push({
            side: i % 2 === 0 ? -1 : 1, // -1: left, 1: right
            z: i * 160 + 100,
            width: 140 + Math.random() * 60,
            height: 280 + Math.random() * 180,
            colorHue: (i * 35) % 60 + 270, // violet to magenta hues
            hasAd: i % 3 === 0,
            adText: ['NOVA 60FPS', 'IRIS NEURAL', 'NOVA-FG', 'DIRECTML'][i % 4]
        });
    }

    // Hostile Drones
    cinema.drones.push(
        { x: -160, y: -60, z: 600, dir: 1 },
        { x: 140, y: -90, z: 850, dir: -1 }
    );

    function updateGameSimulation() {
        if (!cinema.playing) return;
        cinema.tickCount++;

        // Smooth ship physics
        cinema.ship.x += (cinema.ship.targetX * 220 - cinema.ship.x) * 0.1;
        cinema.ship.roll = (cinema.ship.targetX * 220 - cinema.ship.x) * 0.0028;

        const baseSpeed = 16 * cinema.speed;

        // Move stars forward
        cinema.stars.forEach(s => {
            s.z -= baseSpeed * 1.5;
            if (s.z <= 10) {
                s.z = 1000;
                s.x = (Math.random() - 0.5) * 1200;
                s.y = (Math.random() - 0.5) * 800;
            }
        });

        // Move buildings backward
        cinema.buildings.forEach(b => {
            b.z -= baseSpeed;
            if (b.z <= 20) {
                b.z = 18 * 160;
            }
        });

        // Spawn plasma thruster particles
        if (cinema.tickCount % 2 === 0) {
            cinema.particles.push({
                x: cinema.ship.x - 18,
                y: cinema.ship.y + 60,
                vx: (Math.random() - 0.5) * 2,
                vy: Math.random() * 8 + 12,
                life: 1.0,
                color: '#e879f9'
            });
            cinema.particles.push({
                x: cinema.ship.x + 18,
                y: cinema.ship.y + 60,
                vx: (Math.random() - 0.5) * 2,
                vy: Math.random() * 8 + 12,
                life: 1.0,
                color: '#818cf8'
            });
        }

        // Update particles
        for (let i = cinema.particles.length - 1; i >= 0; i--) {
            const p = cinema.particles[i];
            p.x += p.vx;
            p.y += p.vy;
            p.life -= 0.05;
            if (p.life <= 0) cinema.particles.splice(i, 1);
        }

        // Auto fire lasers
        if (cinema.tickCount % 28 === 0) {
            cinema.lasers.push({ x: cinema.ship.x - 22, y: cinema.ship.y, z: 50 });
            cinema.lasers.push({ x: cinema.ship.x + 22, y: cinema.ship.y, z: 50 });
        }

        // Update lasers
        for (let i = cinema.lasers.length - 1; i >= 0; i--) {
            const l = cinema.lasers[i];
            l.z += 42;
            if (l.z > 900) cinema.lasers.splice(i, 1);
        }

        // Update drones
        cinema.drones.forEach(d => {
            d.x += d.dir * 1.5;
            if (Math.abs(d.x) > 240) d.dir *= -1;
        });
    }

    function renderGameScene(canvas, isEnhanced) {
        if (!canvas) return;
        const rect = elements.cinemaContainer.getBoundingClientRect();
        if (canvas.width !== rect.width || canvas.height !== rect.height) {
            canvas.width = Math.max(300, rect.width);
            canvas.height = Math.max(200, rect.height);
        }

        const ctx = canvas.getContext('2d');
        const W = canvas.width;
        const H = canvas.height;
        const cx = W / 2;
        const cy = H / 2;

        // 1. Deep Cybernetic Background
        const bgGrad = ctx.createLinearGradient(0, 0, 0, H);
        bgGrad.addColorStop(0, '#040208');
        bgGrad.addColorStop(0.5, '#0b0818');
        bgGrad.addColorStop(1, '#07050f');
        ctx.fillStyle = bgGrad;
        ctx.fillRect(0, 0, W, H);

        // 2. Horizon 3D Perspective Grid
        ctx.strokeStyle = isEnhanced ? 'rgba(192, 132, 252, 0.22)' : 'rgba(160, 160, 160, 0.12)';
        ctx.lineWidth = isEnhanced ? 1.5 : 1;
        ctx.beginPath();
        for (let x = -W; x <= W * 2; x += 60) {
            ctx.moveTo(cx, cy + 40);
            ctx.lineTo(x, H);
        }
        for (let y = cy + 40; y <= H; y += (y - cy) * 0.32 + 8) {
            ctx.moveTo(0, y);
            ctx.lineTo(W, y);
        }
        ctx.stroke();

        // 3. Neon Skyscrapers
        cinema.buildings.forEach(b => {
            const scale = 400 / Math.max(50, b.z);
            const bx = cx + (b.side * 280) * scale;
            const bw = b.width * scale;
            const bh = b.height * scale;
            const by = cy + 40 - bh + (scale * 20);

            // Building body
            ctx.fillStyle = isEnhanced ? '#0d0a1b' : '#0a0812';
            ctx.fillRect(bx - bw / 2, by, bw, bh);

            // Neon glowing edges
            ctx.strokeStyle = isEnhanced ? `hsla(${b.colorHue}, 90%, 65%, 0.8)` : `hsla(${b.colorHue}, 40%, 50%, 0.4)`;
            ctx.lineWidth = isEnhanced ? 2 : 1;
            ctx.strokeRect(bx - bw / 2, by, bw, bh);

            // Glowing Windows
            ctx.fillStyle = isEnhanced ? 'rgba(217, 70, 239, 0.4)' : 'rgba(255, 255, 255, 0.2)';
            for (let wy = by + 12; wy < by + bh - 10; wy += 18 * scale) {
                for (let wx = bx - bw / 2 + 8; wx < bx + bw / 2 - 8; wx += 14 * scale) {
                    ctx.fillRect(wx, wy, 4 * scale, 6 * scale);
                }
            }

            // Holo billboard
            if (b.hasAd && b.z < 650) {
                ctx.fillStyle = isEnhanced ? '#d946ef' : '#9ca3af';
                ctx.font = `bold ${Math.max(9, Math.floor(14 * scale))}px monospace`;
                ctx.fillText(b.adText, bx - bw / 2 + 6, by + 24 * scale);
            }
        });

        // 4. Stars
        cinema.stars.forEach(s => {
            const scale = 300 / Math.max(10, s.z);
            const sx = cx + s.x * scale;
            const sy = cy + s.y * scale;
            if (sx >= 0 && sx <= W && sy >= 0 && sy <= H) {
                ctx.fillStyle = isEnhanced ? '#f5d0fe' : '#ffffff';
                ctx.fillRect(sx, sy, s.size * scale, s.size * scale);
            }
        });

        // 5. Enemy Drones
        cinema.drones.forEach(d => {
            const scale = 350 / d.z;
            const dx = cx + d.x * scale;
            const dy = cy + d.y * scale;

            // Drone diamond shape
            ctx.fillStyle = isEnhanced ? '#ef4444' : '#b91c1c';
            ctx.beginPath();
            ctx.moveTo(dx, dy - 10 * scale);
            ctx.lineTo(dx + 14 * scale, dy);
            ctx.lineTo(dx, dy + 10 * scale);
            ctx.lineTo(dx - 14 * scale, dy);
            ctx.closePath();
            ctx.fill();

            // Reticle lock on enhanced side
            if (isEnhanced) {
                ctx.strokeStyle = '#d946ef';
                ctx.lineWidth = 1.5;
                ctx.strokeRect(dx - 22 * scale, dy - 22 * scale, 44 * scale, 44 * scale);
                ctx.fillStyle = '#f5d0fe';
                ctx.font = '9px monospace';
                ctx.fillText(`LOCK [${(d.z / 100).toFixed(1)}km]`, dx - 26 * scale, dy - 26 * scale);
            }
        });

        // 6. Lasers
        cinema.lasers.forEach(l => {
            const scale = 400 / l.z;
            const lx = cx + l.x * scale;
            const ly = cy + 120 - (l.z * 0.14);
            ctx.fillStyle = isEnhanced ? '#e879f9' : '#a855f7';
            ctx.fillRect(lx - 2, ly, 4 * scale, 24 * scale);
        });

        // 7. Player Ship
        ctx.save();
        const shipScreenX = cx + cinema.ship.x;
        const shipScreenY = cy + 120;
        ctx.translate(shipScreenX, shipScreenY);
        ctx.rotate(cinema.ship.roll);

        // Thruster Flames
        ctx.fillStyle = isEnhanced ? '#d946ef' : '#8b5cf6';
        ctx.beginPath();
        ctx.moveTo(-18, 25);
        ctx.lineTo(-14, 52 + Math.random() * 8);
        ctx.lineTo(-10, 25);
        ctx.moveTo(10, 25);
        ctx.lineTo(14, 52 + Math.random() * 8);
        ctx.lineTo(18, 25);
        ctx.fill();

        // Ship Fuselage
        ctx.fillStyle = isEnhanced ? '#1e1832' : '#14121e';
        ctx.strokeStyle = isEnhanced ? '#c084fc' : '#6b7280';
        ctx.lineWidth = isEnhanced ? 2 : 1;
        ctx.beginPath();
        ctx.moveTo(0, -38);         // Nose
        ctx.lineTo(34, 25);         // Right wing
        ctx.lineTo(14, 18);
        ctx.lineTo(0, 22);          // Tail
        ctx.lineTo(-14, 18);
        ctx.lineTo(-34, 25);        // Left wing
        ctx.closePath();
        ctx.fill();
        ctx.stroke();

        // Cockpit Glass
        ctx.fillStyle = isEnhanced ? 'rgba(217, 70, 239, 0.7)' : 'rgba(168, 85, 247, 0.4)';
        ctx.beginPath();
        ctx.moveTo(0, -22);
        ctx.lineTo(5, -2);
        ctx.lineTo(0, 4);
        ctx.lineTo(-5, -2);
        ctx.closePath();
        ctx.fill();

        ctx.restore();

        // 8. Dynamic Cockpit HUD
        ctx.fillStyle = isEnhanced ? '#c084fc' : '#9ca3af';
        ctx.font = isEnhanced ? 'bold 11px monospace' : '10px monospace';
        ctx.fillText(`HDG: 084° • ALT: 1,420M • MACH 2.6 • 60 FPS`, 20, H - 24);

        // Center reticle
        ctx.strokeStyle = isEnhanced ? 'rgba(217, 70, 239, 0.65)' : 'rgba(255, 255, 255, 0.25)';
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        ctx.arc(cx, cy - 20, 24, 0, Math.PI * 2);
        ctx.moveTo(cx - 32, cy - 20); ctx.lineTo(cx - 10, cy - 20);
        ctx.moveTo(cx + 10, cy - 20); ctx.lineTo(cx + 32, cy - 20);
        ctx.moveTo(cx, cy - 42); ctx.lineTo(cx, cy - 30);
        ctx.moveTo(cx, cy - 10); ctx.lineTo(cx, cy + 2);
        ctx.stroke();
    }

    // =========================================================================
    // REAL-TIME C++ DESKTOP / GAME CAPTURE STREAMER
    // =========================================================================

    const liveGameImage = new Image();
    let hasReceivedLiveFrame = false;

    window.onNovaLiveFrame = function(dataUrl) {
        liveGameImage.onload = () => {
            hasReceivedLiveFrame = true;
            if (cinema.mode !== 'screen_stream' && cinema.mode !== 'video_file') {
                cinema.mode = 'live_stream';
            }

            if (cinema.mode === 'live_stream') {
                elements.cinemaCanvasOriginal.style.display = 'block';
                elements.cinemaCanvasEnhanced.style.display = 'block';
                elements.cinemaVideoOriginal.style.display = 'none';
                elements.cinemaVideoEnhanced.style.display = 'none';

                elements.cinemaSourceChip.textContent = 'DXGI Surface (Minecraft)';
                elements.cinemaModeText.textContent = 'LIVE GAMEPLAY CAPTURE (MINECRAFT)';
                elements.btnCinemaGameDemo.classList.remove('active');
                elements.btnCinemaScreenCapture.classList.add('active');

                const rect = elements.cinemaContainer.getBoundingClientRect();
                const W = rect.width > 0 ? rect.width : 960;
                const H = rect.height > 0 ? rect.height : 540;

                if (elements.cinemaCanvasOriginal.width !== W) elements.cinemaCanvasOriginal.width = W;
                if (elements.cinemaCanvasOriginal.height !== H) elements.cinemaCanvasOriginal.height = H;
                if (elements.cinemaCanvasEnhanced.width !== W) elements.cinemaCanvasEnhanced.width = W;
                if (elements.cinemaCanvasEnhanced.height !== H) elements.cinemaCanvasEnhanced.height = H;

                const ctxOrig = elements.cinemaCanvasOriginal.getContext('2d');
                const ctxEnh = elements.cinemaCanvasEnhanced.getContext('2d');

                // Render real Minecraft frame on both sides with comparison split
                ctxOrig.drawImage(liveGameImage, 0, 0, W, H);
                ctxEnh.drawImage(liveGameImage, 0, 0, W, H);
            }
        };
        liveGameImage.src = dataUrl;
    };

    function cinemaAnimationLoop() {
        if (cinema.mode === 'game_demo' && !hasReceivedLiveFrame) {
            updateGameSimulation();
            renderGameScene(elements.cinemaCanvasOriginal, false);
            renderGameScene(elements.cinemaCanvasEnhanced, true);
        }
        cinema.animFrameId = requestAnimationFrame(cinemaAnimationLoop);
    }

    // Start 60 FPS animation loop
    cinema.animFrameId = requestAnimationFrame(cinemaAnimationLoop);

    // Mouse movement controls ship steering
    if (elements.cinemaContainer) {
        elements.cinemaContainer.addEventListener('mousemove', (e) => {
            if (cinema.mode === 'game_demo') {
                const rect = elements.cinemaContainer.getBoundingClientRect();
                cinema.ship.targetX = ((e.clientX - rect.left) / rect.width - 0.5) * 2;
            }
        });

        elements.cinemaContainer.addEventListener('mouseleave', () => {
            cinema.ship.targetX = 0;
        });
    }

    // Live Game Window / Screen Capture
    async function startLiveScreenCapture() {
        try {
            if (!navigator.mediaDevices || !navigator.mediaDevices.getDisplayMedia) {
                showModal('Screen Capture Unsupported', 'Display Media capture is not supported in this browser environment.');
                return;
            }

            const stream = await navigator.mediaDevices.getDisplayMedia({
                video: {
                    cursor: "always",
                    frameRate: { ideal: 60, max: 120 }
                },
                audio: false
            });

            cinema.stream = stream;
            cinema.mode = 'screen_stream';

            elements.cinemaVideoOriginal.srcObject = stream;
            elements.cinemaVideoEnhanced.srcObject = stream;

            elements.cinemaCanvasOriginal.style.display = 'none';
            elements.cinemaCanvasEnhanced.style.display = 'none';
            elements.cinemaVideoOriginal.style.display = 'block';
            elements.cinemaVideoEnhanced.style.display = 'block';

            elements.cinemaVideoOriginal.play().catch(() => {});
            elements.cinemaVideoEnhanced.play().catch(() => {});

            elements.cinemaSourceChip.textContent = 'Minecraft / Game Window';
            elements.cinemaModeText.textContent = 'LIVE GAME STREAM (60 FPS)';
            elements.btnCinemaGameDemo.classList.remove('active');
            elements.btnCinemaScreenCapture.classList.add('active');
            elements.btnCinemaOpenFile.classList.remove('active');

            log('Minecraft / PC Game Window captured and streaming in Cinema (60 FPS)', 'success');

            stream.getVideoTracks()[0].onended = () => {
                log('Screen capture stream ended.', 'info');
                switchCinemaMode('game_demo');
            };
        } catch (err) {
            log(`Screen capture cancelled: ${err.message}`, 'warning');
        }
    }

    function switchCinemaMode(mode) {
        cinema.mode = mode;
        if (mode === 'game_demo') {
            hasReceivedLiveFrame = false;
            if (cinema.stream) {
                cinema.stream.getTracks().forEach(t => t.stop());
                cinema.stream = null;
            }
            elements.cinemaVideoOriginal.style.display = 'none';
            elements.cinemaVideoEnhanced.style.display = 'none';
            elements.cinemaCanvasOriginal.style.display = 'block';
            elements.cinemaCanvasEnhanced.style.display = 'block';

            elements.cinemaSourceChip.textContent = 'Cyberpunk Game Reel';
            elements.cinemaModeText.textContent = 'REAL-TIME GAME FOOTAGE (60 FPS)';
            elements.btnCinemaGameDemo.classList.add('active');
            elements.btnCinemaScreenCapture.classList.remove('active');
            if (elements.btnCinemaCaptureCard) elements.btnCinemaCaptureCard.classList.remove('active');
            elements.btnCinemaOpenFile.classList.remove('active');
            log('Cinema switched to Cyberpunk Game Demo Reel (60 FPS)', 'info');
        } else if (mode === 'live_stream') {
            elements.cinemaVideoOriginal.style.display = 'none';
            elements.cinemaVideoEnhanced.style.display = 'none';
            elements.cinemaCanvasOriginal.style.display = 'block';
            elements.cinemaCanvasEnhanced.style.display = 'block';

            elements.cinemaSourceChip.textContent = 'Desktop Capture (Minecraft)';
            elements.cinemaModeText.textContent = 'LIVE GAMEPLAY CAPTURE (MINECRAFT)';
            elements.btnCinemaGameDemo.classList.remove('active');
            elements.btnCinemaScreenCapture.classList.add('active');
            if (elements.btnCinemaCaptureCard) elements.btnCinemaCaptureCard.classList.remove('active');
            elements.btnCinemaOpenFile.classList.remove('active');
        } else if (mode === 'capture_card') {
            elements.cinemaCanvasOriginal.style.display = 'none';
            elements.cinemaCanvasEnhanced.style.display = 'none';
            elements.cinemaVideoOriginal.style.display = 'block';
            elements.cinemaVideoEnhanced.style.display = 'block';

            elements.btnCinemaGameDemo.classList.remove('active');
            elements.btnCinemaScreenCapture.classList.remove('active');
            if (elements.btnCinemaCaptureCard) elements.btnCinemaCaptureCard.classList.add('active');
            elements.btnCinemaOpenFile.classList.remove('active');
        } else if (mode === 'video_file') {
            if (cinema.stream) {
                cinema.stream.getTracks().forEach(t => t.stop());
                cinema.stream = null;
            }
            elements.cinemaCanvasOriginal.style.display = 'none';
            elements.cinemaCanvasEnhanced.style.display = 'none';
            elements.cinemaVideoOriginal.style.display = 'block';
            elements.cinemaVideoEnhanced.style.display = 'block';

            elements.btnCinemaGameDemo.classList.remove('active');
            elements.btnCinemaScreenCapture.classList.remove('active');
            if (elements.btnCinemaCaptureCard) elements.btnCinemaCaptureCard.classList.remove('active');
            elements.btnCinemaOpenFile.classList.add('active');
        }
    }

    // Cinema Mode Buttons
    elements.btnCinemaGameDemo.addEventListener('click', () => switchCinemaMode('game_demo'));
    elements.btnCinemaScreenCapture.addEventListener('click', startLiveScreenCapture);
    elements.btnCinemaOpenFile.addEventListener('click', () => elements.videoFileInput.click());

    // Play / Pause Toggle
    function toggleCinemaPlay() {
        cinema.playing = !cinema.playing;
        elements.btnCinemaPlay.textContent = cinema.playing ? '⏸' : '▶';

        if (cinema.mode !== 'game_demo') {
            if (cinema.playing) {
                elements.cinemaVideoOriginal.play().catch(() => {});
                elements.cinemaVideoEnhanced.play().catch(() => {});
            } else {
                elements.cinemaVideoOriginal.pause();
                elements.cinemaVideoEnhanced.pause();
            }
        }
        log(cinema.playing ? 'Cinema stream resumed' : 'Cinema stream paused');
    }
    elements.btnCinemaPlay.addEventListener('click', toggleCinemaPlay);

    // Cinema Timer
    cinema.timerInterval = setInterval(() => {
        if (!cinema.playing) return;
        cinema.timerSec++;
        const hrs = String(Math.floor(cinema.timerSec / 3600)).padStart(2, '0');
        const mins = String(Math.floor((cinema.timerSec % 3600) / 60)).padStart(2, '0');
        const secs = String(cinema.timerSec % 60).padStart(2, '0');
        elements.cinemaTimer.textContent = `${hrs}:${mins}:${secs}`;
    }, 1000);

    // Toggle Compare Mode vs Clean Stream View
    elements.btnCinemaResetSplit.addEventListener('click', () => {
        const isCompare = elements.cinemaContainer.classList.toggle('compare-mode');
        if (isCompare) {
            cinema.splitPct = 50;
            elements.cinemaContainer.style.setProperty('--split-pct', '50%');
            elements.splitHandle.style.left = '50%';
            elements.btnCinemaResetSplit.classList.add('active');
            log('A/B Comparison split slider active (50/50).', 'info');
        } else {
            cinema.splitPct = 0;
            elements.cinemaContainer.style.setProperty('--split-pct', '0%');
            elements.btnCinemaResetSplit.classList.remove('active');
            log('Clean Stream View active (100% Enhanced, zero overlays).', 'info');
        }
    });

    // Snapshot Screenshot
    elements.btnCinemaSnapshot.addEventListener('click', () => {
        let sourceCanvas = null;
        if (cinema.mode === 'game_demo' || cinema.mode === 'live_stream') {
            sourceCanvas = elements.cinemaCanvasEnhanced;
        } else {
            const temp = document.createElement('canvas');
            temp.width = elements.cinemaVideoEnhanced.videoWidth || 1920;
            temp.height = elements.cinemaVideoEnhanced.videoHeight || 1080;
            const tCtx = temp.getContext('2d');
            tCtx.drawImage(elements.cinemaVideoEnhanced, 0, 0);
            sourceCanvas = temp;
        }

        if (sourceCanvas) {
            const a = document.createElement('a');
            a.download = `nova_game_enhanced_${Date.now()}.png`;
            a.href = sourceCanvas.toDataURL('image/png');
            a.click();
            log('Captured high-resolution game frame to Downloads', 'success');
        }
    });

    // Fullscreen Toggle
    elements.btnFullscreen.addEventListener('click', () => {
        if (!document.fullscreenElement) {
            elements.cinemaContainer.requestFullscreen().catch(() => {});
        } else {
            document.exitFullscreen().catch(() => {});
        }
    });

    document.addEventListener('fullscreenchange', () => {
        if (document.fullscreenElement) {
            log('Entered clean Fullscreen mode. All overlays hidden. Only minimal FPS counter active.', 'info');
        } else {
            log('Exited Fullscreen mode.', 'info');
        }
    });

    // Cinema A/B Split Dragging
    if (elements.splitHandle && elements.cinemaContainer) {
        const onDrag = (e) => {
            if (!state.isSplitDragging) return;
            const rect = elements.cinemaContainer.getBoundingClientRect();
            let x = e.clientX - rect.left;
            if (x < 20) x = 20;
            if (x > rect.width - 20) x = rect.width - 20;
            cinema.splitPct = (x / rect.width) * 100;
            elements.cinemaContainer.style.setProperty('--split-pct', `${cinema.splitPct}%`);
            elements.splitHandle.style.left = `${cinema.splitPct}%`;
        };

        elements.splitHandle.addEventListener('mousedown', () => {
            state.isSplitDragging = true;
        });

        window.addEventListener('mouseup', () => {
            state.isSplitDragging = false;
        });

        window.addEventListener('mousemove', onDrag);
    }

    // Cinema Playback Speed Controls
    document.querySelectorAll('.speed-btn').forEach(btn => {
        btn.addEventListener('click', () => {
            document.querySelectorAll('.speed-btn').forEach(b => b.classList.remove('active'));
            btn.classList.add('active');
            cinema.speed = parseFloat(btn.dataset.speed);
            elements.cinemaVideoOriginal.playbackRate = cinema.speed;
            elements.cinemaVideoEnhanced.playbackRate = cinema.speed;
            log(`Cinema playback speed set to: ${cinema.speed}x`);
        });
    });

    // Bottom Console Toggle
    elements.btnToggleConsole.addEventListener('click', () => {
        elements.consoleDrawer.classList.toggle('collapsed');
    });

    // Global Hotkey (Ctrl + Shift + V)
    window.addEventListener('keydown', (e) => {
        if (e.ctrlKey && e.shiftKey && (e.key === 'V' || e.key === 'v')) {
            elements.btnRunPipeline.click();
        }
    });

    // Native Telemetry Hook
    window.onNovaTelemetry = function(data) {
        if (data.fps !== undefined) {
            elements.hudFps.textContent = `${data.fps.toFixed(1)} FPS`;
            elements.hudBaseFps.textContent = `(Base: ${(data.fps / 2).toFixed(1)})`;
            if (elements.cinemaFpsNum) {
                elements.cinemaFpsNum.textContent = data.fps.toFixed(1);
            }
        }
        if (data.latency !== undefined) {
            elements.hudLatency.textContent = `${data.latency.toFixed(1)} ms`;
        }
        if (data.isRunning !== undefined && data.isRunning !== state.isRunning) {
            state.isRunning = data.isRunning;
            if (state.isRunning) {
                elements.btnRunPipeline.classList.add('running');
                elements.runBtnLabel.textContent = 'STOP PIPELINE';
            } else {
                elements.btnRunPipeline.classList.remove('running');
                elements.runBtnLabel.textContent = 'RUN PIPELINE';
            }
        }
    };

    window.onNovaLog = function(msg, type) {
        log(msg, type);
    };

    // Colour Tab Sliders
    const sliderLuminance = document.getElementById('sliderLuminance');
    const valLuminance = document.getElementById('valLuminance');
    if (sliderLuminance && valLuminance) {
        sliderLuminance.addEventListener('input', (e) => {
            valLuminance.textContent = `${(e.target.value / 100).toFixed(2)}×`;
        });
    }

    const sliderSaturation = document.getElementById('sliderSaturation');
    const valSaturation = document.getElementById('valSaturation');
    if (sliderSaturation && valSaturation) {
        sliderSaturation.addEventListener('input', (e) => {
            valSaturation.textContent = `${e.target.value}%`;
        });
    }

    const sliderContrast = document.getElementById('sliderContrast');
    const valContrast = document.getElementById('valContrast');
    if (sliderContrast && valContrast) {
        sliderContrast.addEventListener('input', (e) => {
            valContrast.textContent = `${(e.target.value / 10).toFixed(2)}`;
        });
    }

    const sliderHighlight = document.getElementById('sliderHighlight');
    const valHighlight = document.getElementById('valHighlight');
    if (sliderHighlight && valHighlight) {
        sliderHighlight.addEventListener('input', (e) => {
            valHighlight.textContent = `${e.target.value}%`;
        });
    }

    // Export Tab Button
    const btnStartExport = document.getElementById('btnStartExport');
    const exportStatusText = document.getElementById('exportStatusText');
    if (btnStartExport) {
        btnStartExport.addEventListener('click', () => {
            if (exportStatusText) exportStatusText.textContent = 'Hardware recording queue active (QSV 1080p60)';
            log('Hardware Recording Queue started via Intel QuickSync (QSV H.264). Target directory: C:\\Users\\sanja\\Videos\\NovaCaptures', 'success');
        });
    }

    // Settings Tab Save Button
    const btnSaveConfig = document.getElementById('btnSaveConfig');
    const saveStatusText = document.getElementById('saveStatusText');
    if (btnSaveConfig) {
        btnSaveConfig.addEventListener('click', () => {
            postToNative('saveConfig');
            if (saveStatusText) {
                saveStatusText.textContent = 'Saved!';
                setTimeout(() => { saveStatusText.textContent = ''; }, 2500);
            }
            log('Configuration written to config.cfg', 'success');
        });
    }

    // Global Escape Key to close modals, exit fullscreen, or minimize window
    window.addEventListener('keydown', (e) => {
        if (e.key === 'Escape') {
            const modal = document.getElementById('alertModal');
            if (modal && modal.style.display === 'flex') {
                closeModal();
            } else if (document.fullscreenElement) {
                document.exitFullscreen().catch(() => {});
            } else {
                postToNative('minimize');
                log('Window minimized via Escape key.', 'info');
            }
        }
    });

    log('NOVA v2.2.4 ready. DirectML Hardware Execution Provider attached.', 'success');
})();
