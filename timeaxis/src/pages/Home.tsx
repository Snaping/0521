import { useCallback, useEffect, useMemo, useRef, useState } from 'react'
import { events, eras, type Era, type HistoryEvent } from '@/data/events'
import {
  Pyramid, Scroll, BookOpen, Landmark, Castle, Swords, Palette,
  GraduationCap, FileSignature, Church, Ship, Atom, Flag, Flame,
  Anchor, ShieldAlert, Heart, Rocket, Waypoints, Smartphone, Cpu,
  X, MapPin, Users, Sparkles, ChevronLeft, ChevronRight,
} from 'lucide-react'

const iconMap: Record<string, React.ComponentType<{ size?: number; className?: string }>> = {
  Pyramid, Scroll, BookOpen, Landmark, Castle, Swords, Palette,
  GraduationCap, FileSignature, Church, Ship, Atom, Flag, Flame,
  Anchor, ShieldAlert, Heart, Rocket, Waypoints, Smartphone, Cpu,
}

function formatYear(y: number) {
  if (y < 0) return `公元前 ${Math.abs(y)} 年`
  return `公元 ${y} 年`
}

function getEraColor(era: Era) {
  return eras.find((e) => e.key === era) ?? eras[0]
}

export default function Home() {
  const scrollRef = useRef<HTMLDivElement>(null)
  const cardRefs = useRef<Record<string, HTMLDivElement | null>>({})
  const [activeEventId, setActiveEventId] = useState<string>(events[events.length - 1].id)
  const [selected, setSelected] = useState<HistoryEvent | null>(null)
  const [initialized, setInitialized] = useState(false)
  const didInit = useRef(false)
  const dragState = useRef({
    startX: 0,
    startScroll: 0,
    moved: false,
    dragging: false,
  })
  const programmaticScroll = useRef(false)

  const activeEvent = useMemo(
    () => events.find((e) => e.id === activeEventId) ?? events[0],
    [activeEventId],
  )

  const activeEra = getEraColor(activeEvent.era)

  const scrollToEvent = useCallback((id: string, smooth = true) => {
    const el = scrollRef.current
    if (!el) return false
    const target = cardRefs.current[id]
    if (!target) return false
    const offset = target.offsetLeft - el.clientWidth / 2 + target.clientWidth / 2
    programmaticScroll.current = true
    el.scrollTo({ left: offset, behavior: smooth ? 'smooth' : 'auto' })
    setTimeout(() => {
      programmaticScroll.current = false
    }, 600)
    return true
  }, [])

  useEffect(() => {
    const el = scrollRef.current
    if (!el) return
    const timer = setTimeout(() => {
      el.scrollLeft = el.scrollWidth
      didInit.current = true
      setInitialized(true)
    }, 50)
    return () => clearTimeout(timer)
  }, [])

  useEffect(() => {
    if (!initialized) return
    scrollToEvent(activeEventId, true)
  }, [activeEventId, initialized, scrollToEvent])

  useEffect(() => {
    const el = scrollRef.current
    if (!el) return
    const onScroll = () => {
      if (programmaticScroll.current) return
      const center = el.scrollLeft + el.clientWidth / 2
      let nearest: HistoryEvent | null = null
      let nearestDist = Infinity
      for (const e of events) {
        const card = cardRefs.current[e.id]
        if (!card) continue
        const cardCenter = card.offsetLeft + card.clientWidth / 2
        const d = Math.abs(cardCenter - center)
        if (d < nearestDist) {
          nearestDist = d
          nearest = e
        }
      }
      if (nearest && nearest.id !== activeEventId) {
        setActiveEventId(nearest.id)
      }
    }
    el.addEventListener('scroll', onScroll, { passive: true })
    return () => el.removeEventListener('scroll', onScroll)
  }, [activeEventId, initialized])

  useEffect(() => {
    const onKey = (e: KeyboardEvent) => {
      if (selected) return
      const idx = events.findIndex((ev) => ev.id === activeEventId)
      if (e.key === 'ArrowRight' && idx < events.length - 1) {
        setActiveEventId(events[idx + 1].id)
      } else if (e.key === 'ArrowLeft' && idx > 0) {
        setActiveEventId(events[idx - 1].id)
      }
    }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [activeEventId, selected])

  useEffect(() => {
    const onKey = (e: KeyboardEvent) => {
      if (e.key === 'Escape') setSelected(null)
    }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [])

  const handleMouseDown = (e: React.MouseEvent) => {
    const el = scrollRef.current
    if (!el) return
    dragState.current = {
      startX: e.pageX,
      startScroll: el.scrollLeft,
      moved: false,
      dragging: true,
    }
  }

  const handleMouseMove = (e: React.MouseEvent) => {
    if (!dragState.current.dragging) return
    const el = scrollRef.current
    if (!el) return
    const dx = e.pageX - dragState.current.startX
    if (Math.abs(dx) > 4) {
      dragState.current.moved = true
    }
    if (dragState.current.moved) {
      el.scrollLeft = dragState.current.startScroll - dx
    }
  }

  const handleMouseUp = () => {
    const wasMoved = dragState.current.moved
    dragState.current.dragging = false
    dragState.current.moved = false
    if (wasMoved) {
      programmaticScroll.current = true
      setTimeout(() => {
        programmaticScroll.current = false
      }, 200)
    }
  }

  const handleMouseLeave = () => {
    dragState.current.dragging = false
  }

  const jumpToEra = (era: Era) => {
    const first = events.find((e) => e.era === era)
    if (first) setActiveEventId(first.id)
  }

  const handleCardClick = (e: HistoryEvent) => {
    setActiveEventId(e.id)
    setSelected(e)
  }

  return (
    <div className="relative min-h-screen w-full text-white">
      <header className="relative z-10 flex items-center justify-between px-6 pt-6 md:px-12">
        <div className="flex items-center gap-3">
          <div className="h-9 w-9 rounded-full bg-gradient-to-br from-amber2-400 to-amber2-600 shadow-glow flex items-center justify-center">
            <Sparkles size={18} className="text-ink-900" />
          </div>
          <div className="leading-tight">
            <div className="font-serif text-2xl tracking-wide">Chronos</div>
            <div className="text-xs text-white/60">文明时轴 · 从远古到当代</div>
          </div>
        </div>
        <div className="hidden items-center gap-2 md:flex">
          <span className="text-xs text-white/60">使用 ← → 键 · 或鼠标拖拽</span>
        </div>
      </header>

      <nav className="relative z-10 mt-6 px-6 md:px-12">
        <div className="flex flex-wrap gap-2">
          {eras.map((era) => {
            const isActive = activeEvent.era === era.key
            return (
              <button
                key={era.key}
                onClick={() => jumpToEra(era.key)}
                className={[
                  'group relative rounded-full px-4 py-1.5 text-sm transition-all duration-300',
                  isActive
                    ? 'text-ink-900 shadow-glow'
                    : 'text-white/70 hover:text-white',
                ].join(' ')}
                style={{
                  background: isActive ? era.color : 'rgba(255,255,255,0.05)',
                  border: `1px solid ${isActive ? era.color : 'rgba(255,255,255,0.1)'}`,
                }}
              >
                <span className="relative z-10">{era.label}</span>
              </button>
            )
          })}
        </div>
      </nav>

      <div className="relative z-10 mt-8 flex items-start gap-6 px-6 md:px-12">
        <div className="hidden min-w-[180px] flex-col md:flex">
          <div
            className="font-serif text-[96px] leading-none tracking-tight"
            style={{ color: activeEra.color }}
          >
            {activeEvent.year < 0 ? `前${Math.abs(activeEvent.year)}` : activeEvent.year}
          </div>
          <div className="mt-2 text-xs uppercase tracking-[0.3em] text-white/50">
            当前年份 · {activeEra.label}
          </div>
          <div className="mt-6 space-y-1">
            <div className="h-[2px] w-10" style={{ background: activeEra.color }} />
            <div className="text-xs text-white/40">滑动探索人类文明</div>
          </div>
        </div>

        <div className="flex-1 min-w-0">
          <div
            ref={scrollRef}
            onMouseDown={handleMouseDown}
            onMouseMove={handleMouseMove}
            onMouseUp={handleMouseUp}
            onMouseLeave={handleMouseLeave}
            className="timeline-scroll relative overflow-x-auto overflow-y-hidden"
            style={{ cursor: dragState.current.dragging ? 'grabbing' : 'grab' }}
          >
            <div className="relative py-16 pl-8 pr-[60vw] md:pl-0 md:pr-[50vw]">
              <div
                className="pointer-events-none absolute left-0 right-0 top-1/2 -translate-y-1/2 h-[1px]"
                style={{
                  background:
                    'linear-gradient(90deg, transparent, rgba(212,168,90,0.5) 20%, rgba(212,168,90,0.5) 80%, transparent)',
                }}
              />
              <div
                className="pointer-events-none absolute left-0 right-0 top-1/2 -translate-y-1/2 h-[3px]"
                style={{
                  background:
                    'linear-gradient(90deg, transparent, rgba(120,90,200,0.4) 30%, rgba(120,90,200,0.4) 70%, transparent)',
                  filter: 'blur(3px)',
                }}
              />

              <div className="relative flex gap-10">
                {events.map((e, i) => {
                  const era = getEraColor(e.era)
                  const isActive = e.id === activeEventId
                  const Icon = iconMap[e.icon] ?? Sparkles
                  return (
                    <div
                      key={e.id}
                      ref={(el) => (cardRefs.current[e.id] = el)}
                      className="relative shrink-0"
                    >
                      <div
                        className="relative transition-transform duration-500 ease-out"
                        style={{
                          transform: isActive
                            ? 'translateY(0) scale(1.05)'
                            : i % 2 === 0
                              ? 'translateY(-40px)'
                              : 'translateY(40px)',
                        }}
                      >
                        <button
                          type="button"
                          onClick={() => handleCardClick(e)}
                          className={[
                            'group relative w-[300px] rounded-2xl border backdrop-blur-xl text-left transition-all duration-500',
                            'hover:-translate-y-1 hover:shadow-glow',
                            isActive ? 'ring-1' : '',
                          ].join(' ')}
                          style={{
                            background:
                              'linear-gradient(160deg, rgba(255,255,255,0.06), rgba(255,255,255,0.02))',
                            borderColor: isActive ? era.color : 'rgba(255,255,255,0.1)',
                            boxShadow: isActive
                              ? `0 20px 60px -20px ${era.color}55`
                              : '0 10px 40px -20px rgba(0,0,0,0.6)',
                          }}
                        >
                          <div
                            className="absolute -top-3 left-6 rounded-full px-3 py-0.5 text-[10px] font-medium tracking-wider text-ink-900"
                            style={{ background: era.color }}
                          >
                            {era.label}
                          </div>
                          <div className="flex items-start gap-3 px-5 pt-5">
                            <div
                              className="flex h-11 w-11 shrink-0 items-center justify-center rounded-xl"
                              style={{
                                background: `linear-gradient(135deg, ${era.color}33, ${era.accent}11)`,
                                border: `1px solid ${era.color}55`,
                              }}
                            >
                              <Icon size={20} style={{ color: era.color }} />
                            </div>
                            <div>
                              <div
                                className="font-serif text-lg leading-tight"
                                style={{ color: era.accent }}
                              >
                                {formatYear(e.year)}
                              </div>
                              <div className="mt-1 font-medium leading-snug">
                                {e.title}
                              </div>
                            </div>
                          </div>
                          <div className="px-5 pb-5 pt-3 text-sm leading-relaxed text-white/70">
                            {e.summary}
                          </div>
                          <div
                            className="h-[2px] w-full rounded-b-2xl"
                            style={{
                              background: `linear-gradient(90deg, ${era.color}, transparent)`,
                            }}
                          />
                        </button>
                      </div>

                      <div
                        className="pointer-events-none absolute left-1/2 top-1/2 -translate-x-1/2"
                        style={{
                          transform:
                            i % 2 === 0
                              ? 'translate(-50%, calc(100% + 0px))'
                              : 'translate(-50%, calc(-100% + 0px))',
                        }}
                      >
                        <div
                          className="h-3 w-3 rounded-full"
                          style={{
                            background: isActive ? era.color : era.color + '55',
                            boxShadow: `0 0 14px ${era.color}`,
                          }}
                        />
                      </div>
                    </div>
                  )
                })}
              </div>
            </div>
          </div>

          <div className="mt-2 flex items-center justify-between text-xs text-white/40">
            <div className="flex items-center gap-2">
              <ChevronLeft size={14} /> 公元前 3100 年
            </div>
            <div className="flex items-center gap-2">
              公元 2023 年 <ChevronRight size={14} />
            </div>
          </div>
        </div>
      </div>

      <footer className="relative z-10 mt-16 px-6 pb-8 md:px-12">
        <div className="flex items-center justify-between text-xs text-white/40">
          <div>Chronos · 历史时轴 · 探索文明脉络</div>
          <div className="hidden items-center gap-2 md:flex">
            <span>点击任意卡片查看详情</span>
            <Sparkles size={12} className="text-amber2-500" />
          </div>
        </div>
      </footer>

      {selected && (
        <EventDetail event={selected} onClose={() => setSelected(null)} />
      )}
    </div>
  )
}

function EventDetail({
  event,
  onClose,
}: {
  event: HistoryEvent
  onClose: () => void
}) {
  const era = getEraColor(event.era)
  const Icon = iconMap[event.icon] ?? Sparkles
  return (
    <div
      className="fixed inset-0 z-50 flex items-center justify-center p-4 animate-fade-in"
      onClick={onClose}
    >
      <div className="absolute inset-0 bg-black/70 backdrop-blur-md" />
      <div
        onClick={(e) => e.stopPropagation()}
        className="relative z-10 w-full max-w-2xl overflow-hidden rounded-3xl border border-white/10 bg-gradient-to-br from-ink-800 to-ink-950 shadow-2xl animate-scale-in"
        style={{
          boxShadow: `0 40px 120px -20px ${era.color}66`,
        }}
      >
        <div
          className="absolute inset-x-0 top-0 h-1"
          style={{
            background: `linear-gradient(90deg, transparent, ${era.color}, transparent)`,
          }}
        />
        <button
          onClick={onClose}
          className="absolute right-4 top-4 rounded-full border border-white/10 bg-white/5 p-2 text-white/70 transition hover:bg-white/10 hover:text-white"
        >
          <X size={16} />
        </button>

        <div className="p-8">
          <div className="flex items-center gap-4">
            <div
              className="flex h-14 w-14 items-center justify-center rounded-2xl"
              style={{
                background: `linear-gradient(135deg, ${era.color}44, ${era.accent}11)`,
                border: `1px solid ${era.color}66`,
              }}
            >
              <Icon size={26} style={{ color: era.color }} />
            </div>
            <div>
              <div
                className="font-serif text-sm tracking-wider"
                style={{ color: era.accent }}
              >
                {formatYear(event.year)} · {era.label}
              </div>
              <div className="font-serif text-3xl leading-tight">
                {event.title}
              </div>
            </div>
          </div>

          <p className="mt-6 text-base leading-relaxed text-white/80">
            {event.summary}
          </p>

          <div className="mt-8 grid gap-4 md:grid-cols-2">
            <DetailRow icon={<MapPin size={16} />} label="地点" value={event.location} color={era.color} />
            <DetailRow
              icon={<Users size={16} />}
              label="关键人物"
              value={event.figures.join(' · ')}
              color={era.color}
            />
          </div>

          <div className="mt-6 rounded-2xl border border-white/10 bg-white/[0.03] p-5">
            <div
              className="text-xs uppercase tracking-[0.25em]"
              style={{ color: era.accent }}
            >
              历史影响
            </div>
            <div className="mt-2 text-sm leading-relaxed text-white/80">
              {event.impact}
            </div>
          </div>

          <div className="mt-4 rounded-2xl border border-white/10 bg-white/[0.03] p-5">
            <div
              className="text-xs uppercase tracking-[0.25em]"
              style={{ color: era.accent }}
            >
              延伸阅读
            </div>
            <div className="mt-2 text-sm leading-relaxed text-white/80">
              {event.readMore}
            </div>
          </div>
        </div>
      </div>
    </div>
  )
}

function DetailRow({
  icon,
  label,
  value,
  color,
}: {
  icon: React.ReactNode
  label: string
  value: string
  color: string
}) {
  return (
    <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-4">
      <div className="flex items-center gap-2 text-xs uppercase tracking-[0.25em]" style={{ color }}>
        <span className="opacity-80">{icon}</span>
        <span>{label}</span>
      </div>
      <div className="mt-1 text-sm text-white/85">{value}</div>
    </div>
  )
}
