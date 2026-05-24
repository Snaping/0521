const evolutionData = {
    stages: [
        {
            name: "楔形文字",
            year: "约公元前3200年",
            description: "楔形文字是已知最早的文字系统之一，由苏美尔人发明于美索不达米亚地区。用芦苇杆在湿泥板上刻写，笔画呈楔形。",
            glyphs: {
                A: "𒀭",
                B: "𒁹",
                M: "𒈠",
                W: "𒉺"
            }
        },
        {
            name: "象形文字",
            year: "约公元前3000年",
            description: "古埃及象形文字是一种图画文字系统，使用图形来表示物体或概念，刻在神庙墙壁和纸莎草上。",
            glyphs: {
                A: "𓀀",
                B: "𓁿",
                M: "𓌒",
                W: "𓇋"
            }
        },
        {
            name: "腓尼基字母",
            year: "约公元前1050年",
            description: "腓尼基字母是世界上第一个辅音字母系统，由腓尼基人发明，是现代字母表的祖先。",
            glyphs: {
                A: "𐤀",
                B: "𐤁",
                M: "𐤌",
                W: "𐤅"
            }
        },
        {
            name: "拉丁字母",
            year: "约公元前600年",
            description: "拉丁字母源于伊特鲁里亚字母，经过演变成为现代西方世界最广泛使用的文字系统。",
            glyphs: {
                A: "A",
                B: "B",
                M: "M",
                W: "W"
            }
        }
    ]
};

let currentStage = 0;
let currentChar = 'A';
let isAnimating = false;
let animationId = null;
let animationProgress = 0;

const glyphElements = [
    document.getElementById('glyphA'),
    document.getElementById('glyphB'),
    document.getElementById('glyphC'),
    document.getElementById('glyphD')
];

const stageTitle = document.getElementById('stageTitle');
const stageDescription = document.getElementById('stageDescription');
const evolutionSlider = document.getElementById('evolutionSlider');
const timelineProgress = document.getElementById('timelineProgress');
const stageNodes = document.querySelectorAll('.stage-node');
const stageButtons = document.querySelectorAll('.stage-btn');
const charButtons = document.querySelectorAll('.char-btn');
const compareSlots = [document.getElementById('compareSlot1'), document.getElementById('compareSlot2')];
const draggables = document.querySelectorAll('.draggable');
const playAnimationBtn = document.getElementById('playAnimation');
const playIcon = document.getElementById('playIcon');
const playText = document.getElementById('playText');
const canvas = document.getElementById('evolutionCanvas');
const ctx = canvas.getContext('2d');

function init() {
    updateDisplay();
    setupEventListeners();
    resizeCanvas();
}

function updateDisplay() {
    glyphElements.forEach((glyph, index) => {
        glyph.textContent = evolutionData.stages[index].glyphs[currentChar];
        if (index === currentStage) {
            glyph.classList.remove('hidden');
            glyph.classList.add('visible');
        } else {
            glyph.classList.add('hidden');
            glyph.classList.remove('visible');
        }
    });

    const stage = evolutionData.stages[currentStage];
    stageTitle.textContent = stage.name;
    stageDescription.textContent = stage.description;

    const progress = (currentStage / 3) * 100;
    timelineProgress.style.width = `${progress}%`;
    evolutionSlider.value = (currentStage / 3) * 100;

    stageNodes.forEach((node, index) => {
        if (index === currentStage) {
            node.classList.add('active');
        } else {
            node.classList.remove('active');
        }
    });

    stageButtons.forEach((btn, index) => {
        if (index === currentStage) {
            btn.classList.add('active');
        } else {
            btn.classList.remove('active');
        }
    });

    updateDraggables();
    drawCanvas();
}

function updateDraggables() {
    const glyphMapping = {
        0: evolutionData.stages[0].glyphs[currentChar],
        1: evolutionData.stages[1].glyphs[currentChar],
        2: evolutionData.stages[2].glyphs[currentChar],
        3: evolutionData.stages[3].glyphs[currentChar]
    };

    draggables.forEach(draggable => {
        const stage = parseInt(draggable.dataset.stage);
        const glyphElement = draggable.querySelector('.drag-glyph');
        glyphElement.textContent = glyphMapping[stage];
    });
}

function setupEventListeners() {
    evolutionSlider.addEventListener('input', (e) => {
        const value = parseInt(e.target.value);
        const newStage = Math.round(value / 33.33);
        if (newStage !== currentStage && newStage >= 0 && newStage <= 3) {
            currentStage = newStage;
            updateDisplay();
        }
    });

    stageNodes.forEach(node => {
        node.addEventListener('click', () => {
            currentStage = parseInt(node.dataset.stage);
            updateDisplay();
        });
    });

    stageButtons.forEach(btn => {
        btn.addEventListener('click', () => {
            currentStage = parseInt(btn.dataset.stage);
            updateDisplay();
        });
    });

    charButtons.forEach(btn => {
        btn.addEventListener('click', () => {
            currentChar = btn.dataset.char;
            charButtons.forEach(b => b.classList.remove('active'));
            btn.classList.add('active');
            updateDisplay();
        });
    });

    draggables.forEach(draggable => {
        draggable.addEventListener('dragstart', handleDragStart);
        draggable.addEventListener('dragend', handleDragEnd);
    });

    compareSlots.forEach(slot => {
        slot.addEventListener('dragover', handleDragOver);
        slot.addEventListener('dragleave', handleDragLeave);
        slot.addEventListener('drop', handleDrop);
    });

    playAnimationBtn.addEventListener('click', toggleAnimation);
    window.addEventListener('resize', resizeCanvas);
}

function handleDragStart(e) {
    e.target.classList.add('dragging');
    e.dataTransfer.setData('text/plain', e.target.dataset.stage);
    e.dataTransfer.effectAllowed = 'copy';
}

function handleDragEnd(e) {
    e.target.classList.remove('dragging');
}

function handleDragOver(e) {
    e.preventDefault();
    e.currentTarget.classList.add('drag-over');
    e.dataTransfer.dropEffect = 'copy';
}

function handleDragLeave(e) {
    e.currentTarget.classList.remove('drag-over');
}

function handleDrop(e) {
    e.preventDefault();
    e.currentTarget.classList.remove('drag-over');
    
    const stage = parseInt(e.dataTransfer.getData('text/plain'));
    const slotId = e.currentTarget.dataset.slot;
    const stageData = evolutionData.stages[stage];
    
    e.currentTarget.classList.add('filled');
    e.currentTarget.innerHTML = `
        <div class="compare-content">
            <span class="compare-glyph">${stageData.glyphs[currentChar]}</span>
            <span class="compare-name">${stageData.name}</span>
        </div>
    `;

    setTimeout(() => {
        if (e.currentTarget.classList.contains('filled')) {
            e.currentTarget.innerHTML = '<div class="compare-placeholder">拖拽一个阶段到此处</div>';
            e.currentTarget.classList.remove('filled');
        }
    }, 5000);
}

function toggleAnimation() {
    if (isAnimating) {
        stopAnimation();
    } else {
        startAnimation();
    }
}

function startAnimation() {
    isAnimating = true;
    playAnimationBtn.classList.add('playing');
    playIcon.textContent = '⏸';
    playText.textContent = '暂停动画';
    animationProgress = 0;
    
    const animate = () => {
        if (!isAnimating) return;
        
        animationProgress += 0.5;
        if (animationProgress > 100) {
            animationProgress = 0;
        }
        
        const stage = Math.round(animationProgress / 33.33);
        if (stage !== currentStage && stage <= 3) {
            currentStage = stage;
            updateDisplay();
        }
        
        evolutionSlider.value = animationProgress;
        timelineProgress.style.width = `${animationProgress}%`;
        
        animationId = requestAnimationFrame(animate);
    };
    
    animate();
}

function stopAnimation() {
    isAnimating = false;
    playAnimationBtn.classList.remove('playing');
    playIcon.textContent = '▶';
    playText.textContent = '播放演变动画';
    if (animationId) {
        cancelAnimationFrame(animationId);
    }
}

function resizeCanvas() {
    const container = canvas.parentElement;
    canvas.width = container.clientWidth - 40;
    canvas.height = 200;
    drawCanvas();
}

function drawCanvas() {
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    
    const padding = 60;
    const usableWidth = canvas.width - padding * 2;
    const centerY = canvas.height / 2;
    
    ctx.strokeStyle = 'rgba(255, 255, 255, 0.2)';
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.moveTo(padding, centerY);
    ctx.lineTo(canvas.width - padding, centerY);
    ctx.stroke();
    
    for (let i = 0; i < 4; i++) {
        const x = padding + (usableWidth / 3) * i;
        const isActive = i === currentStage;
        
        ctx.beginPath();
        ctx.arc(x, centerY, isActive ? 12 : 8, 0, Math.PI * 2);
        ctx.fillStyle = isActive ? '#f39c12' : 'rgba(255, 255, 255, 0.3)';
        ctx.fill();
        
        if (isActive) {
            ctx.beginPath();
            ctx.arc(x, centerY, 20, 0, Math.PI * 2);
            ctx.strokeStyle = 'rgba(243, 156, 18, 0.3)';
            ctx.lineWidth = 2;
            ctx.stroke();
        }
        
        ctx.fillStyle = '#e8e8e8';
        ctx.font = isActive ? 'bold 16px Georgia' : '14px Georgia';
        ctx.textAlign = 'center';
        ctx.fillText(evolutionData.stages[i].name, x, centerY + 40);
        
        ctx.font = isActive ? 'bold 36px Georgia' : '28px Georgia';
        ctx.fillStyle = isActive ? '#f39c12' : 'rgba(255, 255, 255, 0.5)';
        ctx.fillText(evolutionData.stages[i].glyphs[currentChar], x, centerY - 30);
    }
    
    const gradient = ctx.createLinearGradient(padding, 0, canvas.width - padding, 0);
    gradient.addColorStop(0, 'rgba(233, 69, 96, 0.8)');
    gradient.addColorStop(1, 'rgba(243, 156, 18, 0.8)');
    
    const progressX = padding + (usableWidth / 100) * ((currentStage / 3) * 100);
    
    ctx.strokeStyle = gradient;
    ctx.lineWidth = 4;
    ctx.beginPath();
    ctx.moveTo(padding, centerY);
    ctx.lineTo(progressX, centerY);
    ctx.stroke();
}

init();
