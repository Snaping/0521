import { motion } from 'framer-motion';
import { Link } from 'react-router-dom';
import { Pickaxe, BookOpen, History, Layers } from 'lucide-react';

export default function Home() {
  return (
    <div className="min-h-screen parchment relative overflow-hidden">
      <div className="absolute inset-0 pointer-events-none">
        <div className="absolute top-10 left-10 text-[120px] opacity-5">层</div>
        <div className="absolute bottom-20 right-16 text-[120px] opacity-5">累</div>
        <div className="absolute top-1/3 right-10 text-[120px] opacity-5">千</div>
        <div className="absolute bottom-10 left-1/3 text-[120px] opacity-5">年</div>
      </div>

      <div className="relative container mx-auto px-6 py-16 md:py-24 max-w-5xl">
        <motion.div
          initial={{ opacity: 0, y: 20 }}
          animate={{ opacity: 1, y: 0 }}
          transition={{ duration: 0.8 }}
          className="text-center mb-12"
        >
          <div className="inline-flex items-center gap-2 px-4 py-1.5 rounded-full border border-earth-500/40 bg-earth-800/40 text-earth-300 text-xs tracking-[0.35em] mb-6">
            <Pickaxe size={14} />
            ARCHAEOLOGY · STRATIGRAPHY
          </div>
          <h1 className="font-serif text-5xl md:text-7xl text-earth-100 leading-tight tracking-[0.2em]">
            层累千年
          </h1>
          <div className="mt-4 text-earth-300 tracking-[0.4em] text-sm">
            一 方 土 层 · 一 部 中 华 文 明 史
          </div>
          <p className="mt-8 text-earth-200/80 max-w-2xl mx-auto leading-relaxed">
            从近现代的瓦当到商周的青铜，从良渚玉琮到山顶洞人的骨针，
            每一次向下挖掘，都是一次向时间深处的回溯。
            在这里，地层便是书页，文物便是文字，我们将用动画化的方式，
            为你翻开这本由泥土写就的大书。
          </p>

          <div className="mt-10 flex items-center justify-center gap-4">
            <Link to="/excavate" className="btn-primary text-base px-8 py-3">
              <Pickaxe size={18} />
              开始挖掘
            </Link>
            <a href="#intro" className="btn-ghost text-base px-6 py-3">
              <BookOpen size={16} />
              了解地层学
            </a>
          </div>
        </motion.div>

        <motion.div
          id="intro"
          initial={{ opacity: 0 }}
          animate={{ opacity: 1 }}
          transition={{ duration: 0.8, delay: 0.3 }}
          className="grid md:grid-cols-3 gap-5 mt-10"
        >
          <FeatureCard
            icon={<Layers size={22} />}
            title="地层的语言"
            text="考古地层学告诉我们，越深处的地层越古老。每一层的颜色、质地、包含物，都在诉说那个时代的故事。"
          />
          <FeatureCard
            icon={<History size={22} />}
            title="七千年叙事"
            text="从旧石器时代的打制石器，到明清的青花瓷器，七个地层串联起中华文明的完整时间线。"
          />
          <FeatureCard
            icon={<Pickaxe size={22} />}
            title="沉浸式发掘"
            text="逐层挖开、文物浮现、深度标尺联动——你不再是旁观者，而是手持手铲的考古工作者。"
          />
        </motion.div>

        <motion.div
          initial={{ opacity: 0, y: 20 }}
          animate={{ opacity: 1, y: 0 }}
          transition={{ duration: 0.8, delay: 0.6 }}
          className="mt-16 rounded-2xl border border-earth-600/30 bg-earth-900/40 p-8"
        >
          <div className="flex items-center gap-3 mb-4">
            <div className="w-8 h-8 rounded-full bg-earth-500/30 flex items-center justify-center">
              <Layers size={16} className="text-earth-300" />
            </div>
            <h3 className="font-serif text-earth-100 text-xl tracking-wider">
              从表土到生土 · 七层叙事
            </h3>
          </div>
          <div className="grid grid-cols-2 md:grid-cols-4 lg:grid-cols-7 gap-3">
            {[
              ['表土层', '近现代', '#7a6b55'],
              ['明清', '明清时期', '#9b7442'],
              ['唐宋', '唐宋时期', '#a6642a'],
              ['秦汉', '秦汉时期', '#8a3b2b'],
              ['商周', '商周时期', '#4b6b5e'],
              ['新石器', '新石器时代', '#6b5a8a'],
              ['生土层', '旧石器时代', '#3a3a3a'],
            ].map(([name, era, color], i) => (
              <div
                key={i}
                className="rounded-lg border border-earth-700/40 p-3 text-center transition-all hover:-translate-y-1 hover:shadow-glow-gold"
                style={{ background: `linear-gradient(180deg, ${color}44 0%, #1e1612 100%)` }}
              >
                <div className="text-[10px] text-earth-400/80 tracking-wider">第 {i + 1} 层</div>
                <div className="mt-1 font-serif text-earth-100 text-sm">{name}</div>
                <div className="text-[11px] text-earth-300/80 mt-0.5">{era}</div>
              </div>
            ))}
          </div>
        </motion.div>

        <div className="mt-12 text-center text-earth-500/70 text-xs tracking-widest">
          © 层累千年 · 一方土层，一部文明
        </div>
      </div>
    </div>
  );
}

function FeatureCard({ icon, title, text }: { icon: React.ReactNode; title: string; text: string }) {
  return (
    <div className="rounded-xl border border-earth-700/40 bg-earth-900/40 p-6 hover:border-earth-400/40 hover:shadow-glow-gold transition-all">
      <div className="w-10 h-10 rounded-lg border border-earth-500/40 bg-earth-800/60 flex items-center justify-center text-earth-300 mb-4">
        {icon}
      </div>
      <h4 className="font-serif text-earth-100 text-lg tracking-wider mb-2">{title}</h4>
      <p className="text-earth-300/80 text-sm leading-relaxed">{text}</p>
    </div>
  );
}
