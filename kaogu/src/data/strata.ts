export interface Artifact {
  id: string;
  name: string;
  dynasty: string;
  period: string;
  material: string;
  location: string;
  description: string;
  emoji: string;
  color: string;
}

export interface StratLayer {
  id: string;
  name: string;
  depth: [number, number];
  era: string;
  eraColor: string;
  eraColorSoft: string;
  description: string;
  artifacts: Artifact[];
}

export const STRAT_LAYERS: StratLayer[] = [
  {
    id: 'L1',
    name: '表土层',
    depth: [0, 0.5],
    era: '近现代',
    eraColor: '#7a6b55',
    eraColorSoft: '#5a4d3d',
    description: '最表层的松散堆积，混杂着现代生活垃圾、建筑残件与植物根系，是考古工作的起点。',
    artifacts: [
      { id: 'L1-A1', name: '青花瓷残片', dynasty: '清代晚—民国', period: '约 1850–1949 年', material: '瓷', location: '河南安阳近郊', emoji: '🏺', color: '#4a6fa5',
        description: '胎质细腻，釉色泛青，底部隐约可见作坊款识，是民间日用瓷的典型代表。' },
      { id: 'L1-A2', name: '铜钱 · 光绪通宝', dynasty: '清代光绪', period: '约 1875–1908 年', material: '铜', location: '山东曲阜', emoji: '🪙', color: '#c9a03b',
        description: '面文楷书，对读，背满文宝源局。虽有流通磨损，却仍可清晰辨识。' },
      { id: 'L1-A3', name: '瓦当残件', dynasty: '近现代', period: '约 1900 年后', material: '陶', location: '河北正定', emoji: '🧱', color: '#a06a3d',
        description: '表面残留卷草纹，应为近代仿古建筑所用，常与老砖混出。' },
    ],
  },
  {
    id: 'L2',
    name: '文化层 · 明清',
    depth: [0.5, 1.5],
    era: '明清时期',
    eraColor: '#9b7442',
    eraColorSoft: '#6f5028',
    description: '农耕与市井生活的堆积层，常见砖瓦、瓷片、灶台遗迹与小型墓葬。',
    artifacts: [
      { id: 'L2-A1', name: '斗彩鸡缸杯', dynasty: '明代成化', period: '约 1465–1487 年', material: '瓷 · 斗彩', location: '江西景德镇御窑址', emoji: '🍶', color: '#e8b4a0',
        description: '杯身绘雌雄双鸡偕雏游于花丛，线条灵动，设色淡雅，被誉为成化官窑之冠。' },
      { id: 'L2-A2', name: '宣德炉', dynasty: '明代宣德', period: '约 1426–1435 年', material: '铜', location: '江苏苏州', emoji: '🫖', color: '#b37a3a',
        description: '以暹罗国进贡之风磨铜精炼而成，器形端庄，皮色温润，为明代铜炉之典范。' },
      { id: 'L2-A3', name: '剔红花卉纹盒', dynasty: '明代永乐', period: '约 1403–1424 年', material: '漆 · 剔红', location: '北京故宫旧藏', emoji: '🎁', color: '#8a2b2b',
        description: '木胎髹朱漆百层，雕牡丹、茶花、菊花，刀锋圆熟不露棱角，为永乐朝雕漆精品。' },
      { id: 'L2-A4', name: '玉如意', dynasty: '清代乾隆', period: '约 1736–1795 年', material: '白玉', location: '江苏扬州', emoji: '🪷', color: '#e8e4d4',
        description: '首作灵芝形，柄浮雕双龙戏珠，玉质凝润，是清宫陈设与赏赐的重要器物。' },
    ],
  },
  {
    id: 'L3',
    name: '文化层 · 唐宋',
    depth: [1.5, 3],
    era: '唐宋时期',
    eraColor: '#a6642a',
    eraColorSoft: '#784419',
    description: '城市与手工业高度发达，常见瓷窑、钱币窖藏、建筑基址与佛教遗存。',
    artifacts: [
      { id: 'L3-A1', name: '唐三彩骆驼载乐俑', dynasty: '唐代', period: '约 8 世纪', material: '陶 · 三彩釉', location: '陕西西安', emoji: '🐫', color: '#b88235',
        description: '骆驼昂首嘶鸣，背上七名乐手围坐演奏，中立一舞女。色彩斑斓，为盛唐气象之缩影。' },
      { id: 'L3-A2', name: '汝窑天青釉盘', dynasty: '北宋', period: '约 1086–1125 年', material: '瓷', location: '河南宝丰清凉寺', emoji: '🥏', color: '#7a93a1',
        description: '釉色如雨过天青，开细冰裂纹，底有芝麻挣钉。传世不足百件，为宋瓷之冠。' },
      { id: 'L3-A3', name: '银鎏金鹦鹉纹盒', dynasty: '唐代', period: '约 9 世纪', material: '银 · 鎏金', location: '陕西法门寺地宫', emoji: '🦜', color: '#d4a566',
        description: '盒面錾刻鹦鹉一对，羽翼舒展，生动灵巧，为唐代金银工艺之精绝者。' },
      { id: 'L3-A4', name: '开元通宝', dynasty: '唐代', period: '621 年始铸', material: '铜', location: '全国各地常见', emoji: '🪙', color: '#b08a3a',
        description: '欧阳询制词并书，"开元"非年号而为"开辟新纪元"之意，开启了中国宝文钱制。' },
    ],
  },
  {
    id: 'L4',
    name: '文化层 · 秦汉',
    depth: [3, 5],
    era: '秦汉时期',
    eraColor: '#8a3b2b',
    eraColorSoft: '#5c261a',
    description: '大一统王朝的文化堆积，常见砖瓦建筑、陶俑、简牍、钱币与铁器。',
    artifacts: [
      { id: 'L4-A1', name: '兵马俑跪射俑', dynasty: '秦代', period: '约 前 221–前 206 年', material: '陶', location: '陕西临潼秦始皇陵', emoji: '🧎', color: '#8a5a3a',
        description: '身披铠甲，左腿蹲曲，右膝着地，双手于身右侧作持弓弩状。神色凝重，如临战阵。' },
      { id: 'L4-A2', name: '金缕玉衣', dynasty: '西汉', period: '约 前 2 世纪', material: '玉片 · 金丝', location: '河北满城汉墓', emoji: '🪬', color: '#d4a566',
        description: '以金丝编缀 2498 片玉片而成，仅帝王及近臣可服，为汉代厚葬观念的极致体现。' },
      { id: 'L4-A3', name: '长信宫灯', dynasty: '西汉', period: '约 前 173 年', material: '铜 · 鎏金', location: '河北满城汉墓', emoji: '🏮', color: '#c9a03b',
        description: '宫女跽坐持灯，右臂自然下垂作灯罩，烟可经袖管进入体内溶于水，设计之巧妙令人叹服。' },
      { id: 'L4-A4', name: '五铢钱', dynasty: '汉至隋', period: '前 118 年始铸', material: '铜', location: '全国各地常见', emoji: '🪙', color: '#a06a3d',
        description: '汉武帝元狩五年始铸，轻重适宜，流通七百余年，是中国历史上最成功的货币之一。' },
    ],
  },
  {
    id: 'L5',
    name: '文化层 · 商周',
    depth: [5, 7],
    era: '商周时期',
    eraColor: '#4b6b5e',
    eraColorSoft: '#2e4439',
    description: '青铜文明的核心层，常见礼器、甲骨、车马坑与贵族墓葬。',
    artifacts: [
      { id: 'L5-A1', name: '后母戊鼎', dynasty: '商代晚期', period: '约 前 1300 年', material: '青铜', location: '河南安阳武官村', emoji: '🔱', color: '#4b6b5e',
        description: '通高 133 厘米，重 832.84 公斤，是中国迄今所见最大最重的青铜器。' },
      { id: 'L5-A2', name: '四羊方尊', dynasty: '商代晚期', period: '约 前 1200 年', material: '青铜', location: '湖南宁乡', emoji: '🐐', color: '#5a7a6b',
        description: '器肩四角铸四羊首，羊角弯曲，昂首耸耳。集线雕、浮雕、圆雕于一体，鬼斧神工。' },
      { id: 'L5-A3', name: '甲骨文片', dynasty: '商代晚期', period: '约 前 14–前 11 世纪', material: '龟甲 / 兽骨', location: '河南安阳殷墟', emoji: '📜', color: '#d4b98a',
        description: '契刻于龟甲兽骨之上，为商王占卜记事之用，是中国已知最早的成熟文字系统。' },
      { id: 'L5-A4', name: '利簋', dynasty: '西周早期', period: '约 前 1046 年', material: '青铜', location: '陕西临潼', emoji: '🍶', color: '#6b8b7e',
        description: '器内底铸铭文 4 行 32 字，记述武王伐纣之事，是目前所知最早的西周青铜器。' },
    ],
  },
  {
    id: 'L6',
    name: '文化层 · 新石器',
    depth: [7, 9],
    era: '新石器时代',
    eraColor: '#6b5a8a',
    eraColorSoft: '#3d335a',
    description: '史前聚落层，含彩陶、玉器、石器与墓葬，记录了中华文明的孕育过程。',
    artifacts: [
      { id: 'L6-A1', name: '彩陶罐 · 仰韶文化', dynasty: '仰韶文化', period: '约 前 5000–前 3000 年', material: '陶', location: '河南渑池仰韶村', emoji: '🏺', color: '#c96a3b',
        description: '橙红陶衣上绘黑彩几何与鱼鸟纹，线条奔放，是中国彩陶艺术的里程碑。' },
      { id: 'L6-A2', name: '玉琮 · 良渚文化', dynasty: '良渚文化', period: '约 前 3300–前 2300 年', material: '玉', location: '浙江余杭', emoji: '💠', color: '#a9c4d1',
        description: '外方内圆，器表刻神人兽面纹，是良渚先民通天礼地的重要礼器，玉质温润如脂。' },
      { id: 'L6-A3', name: '蛋壳黑陶杯', dynasty: '龙山文化', period: '约 前 2500–前 2000 年', material: '陶', location: '山东日照', emoji: '🥃', color: '#1a1a1a',
        description: '器壁薄如蛋壳，仅厚 0.5 毫米，通体漆黑光亮，代表了史前制陶的最高水平。' },
      { id: 'L6-A4', name: '玉龙 · 红山文化', dynasty: '红山文化', period: '约 前 4000–前 3000 年', material: '玉', location: '内蒙古赤峰', emoji: '🐉', color: '#95a86a',
        description: 'C 形龙身，吻部前伸，鬣鬃飞扬，被誉为"中华第一龙"，开中华龙文化之先河。' },
    ],
  },
  {
    id: 'L7',
    name: '生土层 · 旧石器',
    depth: [9, 12],
    era: '旧石器时代',
    eraColor: '#3a3a3a',
    eraColorSoft: '#1c1c1c',
    description: '罕有人类活动的原生地层，偶见打制石器与古人类化石，是地层时间标尺的最底层。',
    artifacts: [
      { id: 'L7-A1', name: '北京人头盖骨', dynasty: '直立人', period: '约 70–20 万年前', material: '人骨化石', location: '北京周口店', emoji: '🦴', color: '#b5a585',
        description: '头骨低平，眉脊粗壮，脑量约 1043 毫升，为直立人重要化石代表。' },
      { id: 'L7-A2', name: '砍砸器', dynasty: '旧石器时代早期', period: '约 100 万年前', material: '石英砂岩', location: '陕西蓝田', emoji: '🪨', color: '#8a7a6a',
        description: '以砾石单面打击而成，刃缘曲折，是古人类最早的工具之一。' },
      { id: 'L7-A3', name: '尖状器', dynasty: '旧石器时代中期', period: '约 20–10 万年前', material: '燧石', location: '山西丁村', emoji: '⚡', color: '#6a5a4a',
        description: '两侧经精心修理，尖端锐利，用于穿刺与挖掘，反映了古人类心智与技艺的进步。' },
      { id: 'L7-A4', name: '骨针', dynasty: '旧石器时代晚期', period: '约 3 万年前', material: '兽骨', location: '北京周口店山顶洞', emoji: '🪡', color: '#e8e4d4',
        description: '针身光滑，针孔细小，表明山顶洞人已能缝制兽皮衣物以抵御严寒。' },
    ],
  },
];
