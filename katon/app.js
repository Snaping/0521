const mangaData = [
    {
        id: 1,
        title: '咒术回战',
        cover: 'https://picsum.photos/300/450?random=10',
        author: '芥见下下',
        category: 'action',
        rating: 9.8,
        views: '2.3亿',
        chapters: 245,
        status: '连载中',
        description: '高中生虎杖悠仁吞下了诅咒之王两面宿傩的手指，从此与诅咒共生的故事开始了。为了保护他人，他加入咒术高专，学习咒术，与各种诅咒战斗。',
        tags: ['热血', '战斗', '奇幻', '校园'],
        lastUpdate: '第245话'
    },
    {
        id: 2,
        title: '鬼灭之刃',
        cover: 'https://picsum.photos/300/450?random=11',
        author: '吾峠呼世晴',
        category: 'action',
        rating: 9.7,
        views: '3.1亿',
        chapters: 205,
        status: '已完结',
        description: '灶门炭治郎为了拯救变成鬼的妹妹祢豆子，踏上了成为鬼杀队剑士的道路。在这个充满鬼怪的世界里，他结识了伙伴，与强大的鬼展开殊死搏斗。',
        tags: ['热血', '战斗', '鬼怪', '励志'],
        lastUpdate: '完结'
    },
    {
        id: 3,
        title: '总之就是非常可爱',
        cover: 'https://picsum.photos/300/450?random=12',
        author: '畑健二郎',
        category: 'romance',
        rating: 9.2,
        views: '8900万',
        chapters: 180,
        status: '连载中',
        description: '由崎星空在命运的夜晚遇到了美少女司，对她一见钟情。两人很快结婚，开始了甜蜜又搞笑的新婚生活。',
        tags: ['恋爱', '日常', '搞笑', '甜宠'],
        lastUpdate: '第180话'
    },
    {
        id: 4,
        title: '葬送的芙莉莲',
        cover: 'https://picsum.photos/300/450?random=13',
        author: '山田钟人',
        category: 'fantasy',
        rating: 9.9,
        views: '1.5亿',
        chapters: 120,
        status: '连载中',
        description: '魔王被打倒后，精灵魔法师芙莉莲与勇者们分别。由于精灵的寿命极长，她开始重新审视与同伴们的冒险，并踏上新的旅程。',
        tags: ['奇幻', '冒险', '治愈', '魔法'],
        lastUpdate: '第120话'
    },
    {
        id: 5,
        title: '间谍过家家',
        cover: 'https://picsum.photos/300/450?random=14',
        author: '远藤达哉',
        category: 'comedy',
        rating: 9.6,
        views: '2.8亿',
        chapters: 95,
        status: '连载中',
        description: '间谍黄昏为了执行任务，需要组建一个假家庭。他的妻子是杀手，女儿是超能力者，三人互相隐瞒身份，开始了搞笑又温馨的家庭生活。',
        tags: ['搞笑', '家庭', '谍战', '温馨'],
        lastUpdate: '第95话'
    },
    {
        id: 6,
        title: ' Chainsaw Man',
        cover: 'https://picsum.photos/300/450?random=15',
        author: '藤本树',
        category: 'action',
        rating: 9.5,
        views: '1.9亿',
        chapters: 170,
        status: '连载中',
        description: '淀治与恶魔波奇塔共生，成为链锯人。他加入公安对魔特异4课，与各种恶魔战斗，在残酷的世界中寻找自己的梦想。',
        tags: ['热血', '黑暗', '战斗', '恶魔'],
        lastUpdate: '第170话'
    },
    {
        id: 7,
        title: '我推的孩子',
        cover: 'https://picsum.photos/300/450?random=16',
        author: '赤坂アカ',
        category: 'romance',
        rating: 9.4,
        views: '1.2亿',
        chapters: 140,
        status: '连载中',
        description: '医生五郎转生为他推的偶像的孩子。在娱乐圈这个光怪陆离的世界里，他和双胞胎妹妹一起成长，揭开偶像背后的真相。',
        tags: ['偶像', '复仇', '演艺圈', '悬疑'],
        lastUpdate: '第140话'
    },
    {
        id: 8,
        title: '石纪元',
        cover: 'https://picsum.photos/300/450?random=17',
        author: '稻垣理一郎',
        category: 'scifi',
        rating: 9.3,
        views: '9800万',
        chapters: 232,
        status: '已完结',
        description: '全世界人类被石化数千年后，天才少年千空苏醒。他要用科学的力量从零开始重建文明，带领人类走出石之世界。',
        tags: ['科幻', '冒险', '科学', '生存'],
        lastUpdate: '完结'
    },
    {
        id: 9,
        title: '进击的巨人',
        cover: 'https://picsum.photos/300/450?random=18',
        author: '谏山创',
        category: 'action',
        rating: 9.8,
        views: '4.5亿',
        chapters: 139,
        status: '已完结',
        description: '人类为了躲避巨人的攻击，生活在三道高墙之中。艾伦亲眼目睹母亲被巨人吃掉后，发誓要消灭所有巨人，揭开这个世界的真相。',
        tags: ['热血', '黑暗', '战斗', '悬疑'],
        lastUpdate: '完结'
    },
    {
        id: 10,
        title: '辉夜大小姐想让我告白',
        cover: 'https://picsum.photos/300/450?random=19',
        author: '赤坂アカ',
        category: 'comedy',
        rating: 9.5,
        views: '1.7亿',
        chapters: 200,
        status: '已完结',
        description: '学生会长白银御行和副会长四宫辉夜互相喜欢，却都不想先告白。于是两人展开了各种头脑战，想方设法让对方先告白。',
        tags: ['搞笑', '恋爱', '校园', '智斗'],
        lastUpdate: '完结'
    },
    {
        id: 11,
        title: '约定的梦幻岛',
        cover: 'https://picsum.photos/300/450?random=20',
        author: '白井海芋',
        category: 'fantasy',
        rating: 9.4,
        views: '1.1亿',
        chapters: 181,
        status: '已完结',
        description: '生活在孤儿院的孩子们发现了令人震惊的真相——他们是供鬼食用的祭品。为了生存，艾玛、诺曼和雷带领孩子们展开越狱计划。',
        tags: ['悬疑', '冒险', '黑暗', '智斗'],
        lastUpdate: '完结'
    },
    {
        id: 12,
        title: '电锯人',
        cover: 'https://picsum.photos/300/450?random=21',
        author: '藤本树',
        category: 'action',
        rating: 9.6,
        views: '2.1亿',
        chapters: 97,
        status: '连载中',
        description: '淀治与恶魔波奇塔共生，成为链锯人。在残酷的世界中，他为了简单的愿望而战斗。',
        tags: ['热血', '黑暗', '战斗'],
        lastUpdate: '第97话'
    }
];

const danmakuData = {
    1: [
        { text: '虎杖太帅了！', color: '#ff6b6b', time: 1 },
        { text: '五条悟出来！', color: '#4ecdc4', time: 2 },
        { text: '宿傩大爷yyds', color: '#ffe66d', time: 3 },
        { text: '这战斗画面绝了', color: '#95e1d3', time: 5 },
        { text: '2024年还有人看吗', color: '#f38181', time: 7 },
        { text: '伏黑惠快用十影', color: '#aa96da', time: 10 },
        { text: '无敌的娜娜明', color: '#fcbad3', time: 12 },
        { text: '羂索出来挨打', color: '#a8d8ea', time: 15 },
    ],
    2: [
        { text: '水调歌头！', color: '#ff6b6b', time: 1 },
        { text: '炎柱永远的神', color: '#ff7675', time: 2 },
        { text: '祢豆子太可爱了', color: '#fd79a8', time: 4 },
        { text: '善逸帅醒时刻', color: '#fdcb6e', time: 6 },
        { text: '猪猪冲啊', color: '#e17055', time: 8 },
        { text: '无惨出来晒太阳', color: '#dfe6e9', time: 10 },
    ],
    3: [
        { text: '狗粮管饱', color: '#ff9ff3', time: 1 },
        { text: '总之就是非常酸', color: '#feca57', time: 2 },
        { text: '这就是爱情吗', color: '#ff6b6b', time: 3 },
        { text: '我酸了你们呢', color: '#48dbfb', time: 5 },
    ],
    4: [
        { text: '神作不解释', color: '#a29bfe', time: 1 },
        { text: '看哭了', color: '#fd79a8', time: 2 },
        { text: '芙莉莲太萌了', color: '#74b9ff', time: 3 },
        { text: '时间的重量', color: '#55efc4', time: 5 },
    ],
    5: [
        { text: '阿尼亚：哇库哇库', color: '#fd79a8', time: 1 },
        { text: '安妮亚表情包', color: '#ffd93d', time: 2 },
        { text: '黄昏帅炸', color: '#6c5ce7', time: 3 },
        { text: '约尔太太美如画', color: '#ff6b6b', time: 4 },
        { text: '彭德！', color: '#74b9ff', time: 6 },
    ],
};

let currentManga = null;
let currentChapter = 1;
let danmakuEnabled = true;
let danmakuList = [];
let danmakuTime = 0;
let danmakuInterval = null;

function init() {
    renderMangaGrid(mangaData);
    renderNewReleases();
    renderRankings();
}

function renderMangaGrid(data) {
    const grid = document.getElementById('manga-grid');
    grid.innerHTML = data.map(manga => `
        <div class="manga-card cursor-pointer" onclick="showMangaDetail(${manga.id})" data-category="${manga.category}">
            <div class="relative rounded-2xl overflow-hidden aspect-[2/3] shadow-lg">
                <img src="${manga.cover}" alt="${manga.title}" class="w-full h-full object-cover">
                <div class="manga-overlay absolute inset-0 bg-gradient-to-t from-black/80 via-black/40 to-transparent flex flex-col justify-end p-4">
                    <span class="text-xs text-gray-300 mb-1">${manga.author}</span>
                    <h4 class="font-bold text-lg">${manga.title}</h4>
                    <div class="flex items-center gap-2 mt-2">
                        <span class="text-yellow-400">⭐ ${manga.rating}</span>
                        <span class="text-xs text-gray-400">${manga.views}阅读</span>
                    </div>
                </div>
                <div class="absolute top-3 left-3">
                    <span class="px-2 py-1 rounded-lg text-xs font-bold ${manga.status === '连载中' ? 'bg-green-500' : 'bg-gray-500'}">
                        ${manga.status}
                    </span>
                </div>
            </div>
            <div class="mt-3">
                <h4 class="font-bold truncate">${manga.title}</h4>
                <p class="text-sm text-gray-400">${manga.lastUpdate}</p>
            </div>
        </div>
    `).join('');
}

function renderNewReleases() {
    const container = document.getElementById('new-releases');
    const newMangas = mangaData.slice(0, 8);
    
    container.innerHTML = newMangas.map(manga => `
        <div class="flex-shrink-0 w-40 cursor-pointer group" onclick="showMangaDetail(${manga.id})">
            <div class="relative rounded-xl overflow-hidden aspect-[2/3]">
                <img src="${manga.cover}" alt="${manga.title}" class="w-full h-full object-cover group-hover:scale-110 transition-transform duration-300">
                <div class="absolute inset-0 bg-gradient-to-t from-black/60 to-transparent"></div>
                <div class="absolute bottom-2 left-2 right-2">
                    <span class="text-xs font-medium truncate block">${manga.title}</span>
                    <span class="text-xs text-gray-300">${manga.lastUpdate}</span>
                </div>
            </div>
        </div>
    `).join('');
}

function renderRankings() {
    const rankings = [
        { id: 'daily-ranking', data: mangaData.slice(0, 5) },
        { id: 'weekly-ranking', data: mangaData.slice(3, 8) },
        { id: 'monthly-ranking', data: mangaData.slice(6, 11) },
    ];
    
    rankings.forEach(({ id, data }) => {
        const container = document.getElementById(id);
        container.innerHTML = data.map((manga, index) => `
            <div class="flex items-center gap-3 cursor-pointer hover:bg-white/5 rounded-lg p-2 transition-colors" onclick="showMangaDetail(${manga.id})">
                <span class="w-6 h-6 rounded-lg flex items-center justify-center text-sm font-bold ${
                    index === 0 ? 'bg-yellow-500 text-black' :
                    index === 1 ? 'bg-gray-300 text-black' :
                    index === 2 ? 'bg-orange-400 text-black' :
                    'bg-white/10'
                }">${index + 1}</span>
                <img src="${manga.cover}" alt="${manga.title}" class="w-12 h-16 rounded-lg object-cover">
                <div class="flex-1 min-w-0">
                    <h5 class="font-medium truncate">${manga.title}</h5>
                    <p class="text-xs text-gray-400">${manga.author}</p>
                </div>
            </div>
        `).join('');
    });
}

function filterCategory(category) {
    document.querySelectorAll('.category-chip').forEach(chip => {
        chip.classList.remove('active');
        if ((category === 'all' && chip.textContent.includes('全部')) || 
            chip.textContent.includes(getCategoryName(category))) {
            chip.classList.add('active');
        }
    });
    
    const filtered = category === 'all' ? mangaData : mangaData.filter(m => m.category === category);
    renderMangaGrid(filtered);
}

function getCategoryName(category) {
    const names = {
        'action': '热血',
        'romance': '恋爱',
        'fantasy': '奇幻',
        'comedy': '搞笑',
        'scifi': '科幻',
        'horror': '恐怖'
    };
    return names[category] || '';
}

function showMangaDetail(mangaId) {
    currentManga = mangaData.find(m => m.id === mangaId);
    if (!currentManga) return;
    
    document.getElementById('home-view').classList.add('hidden');
    document.getElementById('reader-view').classList.add('hidden');
    document.getElementById('detail-view').classList.remove('hidden');
    
    renderDetailView();
    window.scrollTo(0, 0);
}

function renderDetailView() {
    const container = document.getElementById('detail-view');
    const chapters = generateChapters(currentManga.chapters);
    
    container.innerHTML = `
        <div class="relative">
            <div class="absolute inset-0 h-96 overflow-hidden">
                <img src="${currentManga.cover}" alt="" class="w-full h-full object-cover blur-2xl scale-110 opacity-30">
            </div>
            
            <div class="relative max-w-6xl mx-auto px-4 py-12">
                <button onclick="showHome()" class="mb-6 flex items-center gap-2 text-gray-400 hover:text-white transition-colors">
                    <svg class="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24">
                        <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M15 19l-7-7 7-7"></path>
                    </svg>
                    返回首页
                </button>
                
                <div class="flex flex-col md:flex-row gap-8">
                    <div class="md:w-1/3 flex-shrink-0">
                        <div class="rounded-2xl overflow-hidden shadow-2xl sticky top-24">
                            <img src="${currentManga.cover}" alt="${currentManga.title}" class="w-full aspect-[2/3] object-cover">
                        </div>
                        <div class="mt-6 flex gap-3">
                            <button onclick="startReading()" class="flex-1 gradient-manga py-3 rounded-xl font-bold hover:opacity-90 transition-opacity">
                                开始阅读
                            </button>
                            <button class="w-12 h-12 rounded-xl bg-white/10 hover:bg-white/20 transition-colors flex items-center justify-center">
                                ❤️
                            </button>
                            <button class="w-12 h-12 rounded-xl bg-white/10 hover:bg-white/20 transition-colors flex items-center justify-center">
                                ⭐
                            </button>
                        </div>
                    </div>
                    
                    <div class="md:w-2/3">
                        <h1 class="text-4xl font-black mb-4">${currentManga.title}</h1>
                        <p class="text-gray-400 mb-6">作者：${currentManga.author}</p>
                        
                        <div class="flex flex-wrap gap-2 mb-6">
                            ${currentManga.tags.map(tag => `
                                <span class="px-4 py-1 rounded-full bg-white/10 text-sm">${tag}</span>
                            `).join('')}
                        </div>
                        
                        <div class="grid grid-cols-3 gap-4 mb-8">
                            <div class="bg-white/5 rounded-xl p-4 text-center">
                                <div class="text-2xl font-bold text-yellow-400">${currentManga.rating}</div>
                                <div class="text-xs text-gray-400 mt-1">评分</div>
                            </div>
                            <div class="bg-white/5 rounded-xl p-4 text-center">
                                <div class="text-2xl font-bold text-purple-400">${currentManga.views}</div>
                                <div class="text-xs text-gray-400 mt-1">阅读</div>
                            </div>
                            <div class="bg-white/5 rounded-xl p-4 text-center">
                                <div class="text-2xl font-bold text-green-400">${currentManga.chapters}</div>
                                <div class="text-xs text-gray-400 mt-1">章节</div>
                            </div>
                        </div>
                        
                        <div class="mb-8">
                            <h3 class="text-lg font-bold mb-3">简介</h3>
                            <p class="text-gray-300 leading-relaxed">${currentManga.description}</p>
                        </div>
                        
                        <div>
                            <h3 class="text-lg font-bold mb-4">章节目录</h3>
                            <div class="grid grid-cols-2 sm:grid-cols-3 md:grid-cols-4 gap-2 max-h-96 overflow-y-auto scrollbar-hide pr-2">
                                ${chapters.map((chapter, index) => `
                                    <button onclick="readChapter(${index + 1})" 
                                        class="p-3 rounded-xl bg-white/5 hover:bg-white/10 text-left transition-colors">
                                        <div class="font-medium text-sm truncate">${chapter}</div>
                                    </button>
                                `).join('')}
                            </div>
                        </div>
                    </div>
                </div>
            </div>
        </div>
    `;
}

function generateChapters(count) {
    const chapters = [];
    for (let i = 1; i <= Math.min(count, 50); i++) {
        chapters.push(`第${i}话`);
    }
    return chapters;
}

function showHome() {
    document.getElementById('home-view').classList.remove('hidden');
    document.getElementById('detail-view').classList.add('hidden');
    document.getElementById('reader-view').classList.add('hidden');
    stopDanmaku();
    window.scrollTo(0, 0);
}

function startReading() {
    readChapter(1);
}

function readChapter(chapterNum) {
    currentChapter = chapterNum;
    
    document.getElementById('home-view').classList.add('hidden');
    document.getElementById('detail-view').classList.add('hidden');
    document.getElementById('reader-view').classList.remove('hidden');
    
    renderReaderView();
    initDanmaku();
    window.scrollTo(0, 0);
}

function renderReaderView() {
    const container = document.getElementById('reader-view');
    const pages = generateMangaPages();
    
    container.innerHTML = `
        <div class="fixed top-0 left-0 right-0 z-50 bg-black/90 backdrop-blur-md">
            <div class="max-w-6xl mx-auto px-4 h-14 flex items-center justify-between">
                <button onclick="showMangaDetail(${currentManga.id})" class="flex items-center gap-2 text-gray-400 hover:text-white transition-colors">
                    <svg class="w-5 h-5" fill="none" stroke="currentColor" viewBox="0 0 24 24">
                        <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M15 19l-7-7 7-7"></path>
                    </svg>
                    返回
                </button>
                
                <div class="text-center">
                    <h4 class="font-medium">${currentManga.title}</h4>
                    <p class="text-xs text-gray-400">第${currentChapter}话</p>
                </div>
                
                <div class="flex items-center gap-3">
                    <button onclick="toggleDanmaku()" id="danmaku-toggle" class="px-3 py-1 rounded-full text-sm font-medium ${danmakuEnabled ? 'bg-purple-500' : 'bg-white/10'} transition-colors">
                        弹幕 ${danmakuEnabled ? '开' : '关'}
                    </button>
                    <button class="w-8 h-8 rounded-full bg-white/10 hover:bg-white/20 transition-colors flex items-center justify-center text-sm">
                        Aa
                    </button>
                </div>
            </div>
        </div>
        
        <div class="pt-14 pb-20 min-h-screen bg-black">
            <div id="danmaku-container" class="fixed inset-0 z-40 pointer-events-none overflow-hidden" style="top: 56px;"></div>
            
            <div class="max-w-2xl mx-auto px-4 py-8">
                ${pages.map((page, index) => `
                    <div class="mb-4">
                        <img src="${page}" alt="Page ${index + 1}" class="w-full rounded-lg shadow-2xl">
                    </div>
                `).join('')}
            </div>
        </div>
        
        <div class="fixed bottom-0 left-0 right-0 z-50 bg-black/90 backdrop-blur-md border-t border-white/10">
            <div class="max-w-6xl mx-auto px-4 py-3">
                <div class="flex items-center justify-between">
                    <button onclick="prevChapter()" class="px-4 py-2 rounded-lg bg-white/10 hover:bg-white/20 transition-colors text-sm font-medium disabled:opacity-50" ${currentChapter <= 1 ? 'disabled' : ''}>
                        ← 上一话
                    </button>
                    
                    <div class="flex items-center gap-4">
                        <input type="range" min="1" max="${Math.min(currentManga.chapters, 50)}" value="${currentChapter}" 
                            class="w-48 accent-purple-500" onchange="readChapter(parseInt(this.value))">
                        <span class="text-sm text-gray-400">${currentChapter} / ${Math.min(currentManga.chapters, 50)}</span>
                    </div>
                    
                    <button onclick="nextChapter()" class="px-4 py-2 rounded-lg gradient-manga hover:opacity-90 transition-opacity text-sm font-medium disabled:opacity-50" ${currentChapter >= Math.min(currentManga.chapters, 50) ? 'disabled' : ''}>
                        下一话 →
                    </button>
                </div>
            </div>
        </div>
        
        <div id="danmaku-input" class="fixed bottom-20 left-1/2 -translate-x-1/2 z-50 flex gap-2">
            <input type="text" id="danmaku-text" placeholder="发送弹幕..." 
                class="bg-white/10 border border-white/20 rounded-full px-4 py-2 w-64 focus:outline-none focus:border-purple-500 text-sm backdrop-blur-md">
            <input type="color" id="danmaku-color" value="#ffffff" class="w-10 h-10 rounded-full cursor-pointer bg-transparent">
            <button onclick="sendDanmaku()" class="gradient-manga px-4 py-2 rounded-full text-sm font-medium hover:opacity-90 transition-opacity">
                发送
            </button>
        </div>
    `;
}

function generateMangaPages() {
    const pages = [];
    for (let i = 0; i < 8; i++) {
        pages.push(`https://picsum.photos/800/1200?random=${currentManga.id * 100 + currentChapter * 10 + i}`);
    }
    return pages;
}

function prevChapter() {
    if (currentChapter > 1) {
        readChapter(currentChapter - 1);
    }
}

function nextChapter() {
    if (currentChapter < Math.min(currentManga.chapters, 50)) {
        readChapter(currentChapter + 1);
    }
}

function initDanmaku() {
    danmakuList = [];
    danmakuTime = 0;
    
    const initialDanmaku = danmakuData[currentManga.id] || [];
    initialDanmaku.forEach(d => {
        danmakuList.push({
            text: d.text,
            color: d.color,
            top: Math.random() * 60 + 5,
            speed: 8 + Math.random() * 4,
            left: 100,
            id: Date.now() + Math.random()
        });
    });
    
    if (danmakuEnabled) {
        startDanmaku();
    }
}

function startDanmaku() {
    stopDanmaku();
    
    danmakuInterval = setInterval(() => {
        danmakuTime++;
        
        if (danmakuTime % 3 === 0 && danmakuList.length < 20) {
            const randomDanmaku = danmakuData[currentManga.id]?.[Math.floor(Math.random() * (danmakuData[currentManga.id]?.length || 1))];
            if (randomDanmaku) {
                danmakuList.push({
                    text: randomDanmaku.text,
                    color: randomDanmaku.color,
                    top: Math.random() * 60 + 5,
                    speed: 8 + Math.random() * 4,
                    left: 100,
                    id: Date.now() + Math.random()
                });
            }
        }
        
        renderDanmaku();
    }, 100);
}

function stopDanmaku() {
    if (danmakuInterval) {
        clearInterval(danmakuInterval);
        danmakuInterval = null;
    }
}

function renderDanmaku() {
    const container = document.getElementById('danmaku-container');
    if (!container) return;
    
    container.innerHTML = danmakuList.map(d => `
        <div class="absolute whitespace-nowrap text-lg font-bold text-shadow-lg" 
            style="
                left: ${d.left}%;
                top: ${d.top}%;
                color: ${d.color};
                text-shadow: 2px 2px 4px rgba(0,0,0,0.8);
                transform: translateX(-50%);
            ">
            ${d.text}
        </div>
    `).join('');
    
    danmakuList = danmakuList.map(d => ({
        ...d,
        left: d.left - d.speed * 0.5
    })).filter(d => d.left > -50);
}

function toggleDanmaku() {
    danmakuEnabled = !danmakuEnabled;
    const toggleBtn = document.getElementById('danmaku-toggle');
    if (toggleBtn) {
        toggleBtn.textContent = `弹幕 ${danmakuEnabled ? '开' : '关'}`;
        toggleBtn.className = `px-3 py-1 rounded-full text-sm font-medium ${danmakuEnabled ? 'bg-purple-500' : 'bg-white/10'} transition-colors`;
    }
    
    if (danmakuEnabled) {
        startDanmaku();
    } else {
        stopDanmaku();
        const container = document.getElementById('danmaku-container');
        if (container) container.innerHTML = '';
    }
}

function sendDanmaku() {
    const textInput = document.getElementById('danmaku-text');
    const colorInput = document.getElementById('danmaku-color');
    const text = textInput.value.trim();
    
    if (!text) return;
    
    danmakuList.push({
        text: text,
        color: colorInput.value,
        top: Math.random() * 60 + 5,
        speed: 10 + Math.random() * 4,
        left: 100,
        id: Date.now()
    });
    
    textInput.value = '';
}

function showCategory(category) {
    filterCategory(category);
    const section = document.getElementById('manga-grid').parentElement.parentElement;
    section.scrollIntoView({ behavior: 'smooth' });
}

function showRanking() {
    const rankingSection = document.querySelector('#home-view section:last-of-type');
    rankingSection.scrollIntoView({ behavior: 'smooth' });
}

document.addEventListener('DOMContentLoaded', init);