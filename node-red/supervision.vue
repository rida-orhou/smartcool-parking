<template>
  <div class="sc">
    <header class="sc-top">
      <div class="sc-logo">
        <svg viewBox="0 0 40 40" width="44" height="44"><rect x="2" y="2" width="36" height="36" rx="10" fill="#0f2740" stroke="#38bdf8" stroke-opacity=".5"/><path d="M13 27V13h8a5 5 0 0 1 0 10h-8" fill="none" stroke="#38bdf8" stroke-width="3.2" stroke-linecap="round" stroke-linejoin="round"/><circle cx="29" cy="28" r="3" fill="#fb923c"/></svg>
        <div><b>Smart<span>Cool</span> Parking</b><small>Supervision en temps réel · Zone 1</small></div>
      </div>
      <div class="sc-top-r">
        <span class="sc-pill live"><i></i>EN DIRECT</span>
        <span class="sc-pill" :class="manual ? 'warn' : 'ok'">{{ manual ? 'Mode manuel' : 'Mode automatique' }}</span>
        <span class="sc-clock">{{ clock }}</span>
      </div>
    </header>

    <div v-if="etat.complet" class="sc-alert"><span>⛔</span><b>PARKING COMPLET</b> La barrière reste fermée (règle R2)</div>
    <div v-if="etat.critique" class="sc-alert crit"><span>🔥</span><b>TEMPÉRATURE CRITIQUE</b> {{ fmt(temp) }} °C · ventilation forcée (R4)</div>

    <section class="sc-kpis">
      <div class="sc-card kpi">
        <div class="k">Places libres</div>
        <div class="v" :class="libres === 0 ? 'red' : 'grn'">{{ libres }}<small> / 3</small></div>
        <div class="slots"><div v-for="(o, i) in places" :key="i" class="slot" :class="{ occ: o }"><i></i>P{{ i + 1 }}</div></div>
      </div>
      <div class="sc-card kpi ring">
        <div>
          <div class="k">Taux de remplissage</div>
          <div class="v">{{ taux }}<small> %</small></div>
          <div class="sub">{{ 3 - libres }} véhicule{{ 3 - libres > 1 ? 's' : '' }} garé{{ 3 - libres > 1 ? 's' : '' }}</div>
        </div>
        <svg viewBox="0 0 120 120" width="112" height="112">
          <circle cx="60" cy="60" r="50" fill="none" stroke="#16304a" stroke-width="12"/>
          <circle cx="60" cy="60" r="50" fill="none" :stroke="tauxColor" stroke-width="12" stroke-linecap="round" :stroke-dasharray="314.16" :stroke-dashoffset="314.16 * (1 - taux / 100)" transform="rotate(-90 60 60)" class="arc"/>
        </svg>
      </div>
      <div class="sc-card kpi">
        <div class="k">Température</div>
        <div class="v" :class="temp !== null && temp > 28 ? 'hot' : ''">{{ fmt(temp) }}<small> °C</small></div>
        <div class="sub">Humidité {{ hum === null ? '—' : hum + ' %' }} · seuil 28 °C</div>
        <div class="sub prev">Prévision +30 min : <b>{{ prevision }}</b></div>
      </div>
      <div class="sc-card kpi icon">
        <div>
          <div class="k">Ventilateur</div>
          <div class="v" :class="vent ? 'cool' : 'off'">{{ vent ? 'ON' : 'OFF' }}</div>
          <div class="sub">{{ vent ? 'Zone 1 ventilée' : 'À l’arrêt' }}</div>
        </div>
        <svg viewBox="0 0 80 80" width="84" height="84" :class="{ spin: vent }" class="fan">
          <circle cx="40" cy="40" r="36" fill="#0d2136" :stroke="vent ? '#38bdf8' : '#2a4562'" stroke-width="3"/>
          <g class="blades" :fill="vent ? '#38bdf8' : '#3b5a7a'"><path d="M40 10c12 6 12 20 0 30-12-10-12-24 0-30z"/><path d="M66 55c-11 8-24 2-26-15 15-6 28 2 26 15z"/><path d="M14 55c-2-13 11-21 26-15-2 17-15 23-26 15z"/></g>
          <circle cx="40" cy="40" r="6" fill="#e8f0f7"/>
        </svg>
      </div>
      <div class="sc-card kpi icon">
        <div>
          <div class="k">Barrière</div>
          <div class="v" :class="barriere ? 'grn' : 'off'">{{ barriere ? 'Ouverte' : 'Fermée' }}</div>
          <div class="sub">Servo SG90 · entrée</div>
        </div>
        <svg viewBox="0 0 90 70" width="92" height="72">
          <rect x="8" y="30" width="14" height="34" rx="3" fill="#facc15"/>
          <g class="arm" :class="{ open: barriere }"><rect x="15" y="30" width="70" height="8" rx="4" fill="#f8fafc"/><rect x="29" y="30" width="10" height="8" fill="#ef4444"/><rect x="51" y="30" width="10" height="8" fill="#ef4444"/><rect x="73" y="30" width="10" height="8" fill="#ef4444"/></g>
          <circle cx="15" cy="30" r="5" :fill="etat.complet ? '#ef4444' : '#22c55e'"/>
        </svg>
      </div>
    </section>

    <section class="sc-main">
      <div class="sc-card">
        <div class="sc-h"><b>Plan du parking</b><span>Capteurs ultrason HC-SR04 · LED par place</span></div>
        <svg viewBox="0 0 600 300" class="plan">
          <defs><linearGradient id="scCar" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#f8fafc"/><stop offset="1" stop-color="#9fb3c8"/></linearGradient></defs>
          <rect x="0" y="0" width="600" height="300" rx="16" fill="#0b1826"/>
          <rect x="0" y="200" width="600" height="70" fill="#102236"/>
          <line x1="20" y1="235" x2="580" y2="235" stroke="#2e5476" stroke-width="3" stroke-dasharray="18 14"/>
          <g v-for="(o, i) in places" :key="'p' + i" :transform="'translate(' + (150 + i * 140) + ' 0)'">
            <rect x="0" y="24" width="130" height="168" rx="6" :fill="o ? 'rgba(239,68,68,.10)' : 'rgba(34,197,94,.08)'" :stroke="o ? '#ef4444' : '#22c55e'" stroke-opacity=".55" stroke-width="2"/>
            <rect x="45" y="12" width="40" height="12" rx="3" fill="#1d4ed8"/>
            <circle cx="112" cy="18" r="7" :fill="o ? '#ef4444' : '#22c55e'" class="led"/>
            <text x="65" y="176" text-anchor="middle" fill="#5f7690" font-size="18" font-weight="700">P{{ i + 1 }}</text>
            <g v-if="o" class="car"><rect x="30" y="44" width="70" height="112" rx="16" fill="url(#scCar)"/><rect x="38" y="72" width="54" height="30" rx="6" fill="#0f1b2b" opacity=".75"/><rect x="40" y="122" width="50" height="16" rx="5" fill="#0f1b2b" opacity=".5"/></g>
          </g>
          <g transform="translate(70 200)">
            <rect x="-10" y="-14" width="20" height="20" rx="4" fill="#facc15"/>
            <g class="arm2" :class="{ open: barriere }"><rect x="0" y="-8" width="8" height="74" rx="4" fill="#f8fafc"/><rect x="0" y="12" width="8" height="10" fill="#ef4444"/><rect x="0" y="40" width="8" height="10" fill="#ef4444"/></g>
          </g>
          <text x="70" y="180" text-anchor="middle" fill="#5f7690" font-size="14">Entrée</text>
          <g transform="translate(70 90)">
            <rect x="-34" y="-30" width="68" height="60" rx="10" fill="#10233a" stroke="#fb923c" stroke-opacity=".5"/>
            <text x="0" y="-8" text-anchor="middle" fill="#9fb3c8" font-size="12">DHT22</text>
            <text x="0" y="16" text-anchor="middle" :fill="temp !== null && temp > 28 ? '#fb923c' : '#e8f0f7'" font-size="20" font-weight="700">{{ fmt(temp) }}°</text>
          </g>
        </svg>
      </div>
      <div class="sc-card">
        <div class="sc-h"><b>Température · zone 1</b><span>Hystérésis : ON au-dessus de 28 °C, OFF sous 26 °C</span></div>
        <svg viewBox="0 0 640 260" class="chart">
          <defs><linearGradient id="scArea" x1="0" y1="0" x2="0" y2="1"><stop offset="0" :stop-color="lastHot ? '#fb923c' : '#38bdf8'" stop-opacity=".35"/><stop offset="1" :stop-color="lastHot ? '#fb923c' : '#38bdf8'" stop-opacity="0"/></linearGradient></defs>
          <rect :x="cx0" :y="Y(chart.max)" :width="cx1 - cx0" :height="Math.max(0, Y(28) - Y(chart.max))" fill="rgba(251,146,60,.07)"/>
          <rect :x="cx0" :y="Y(28)" :width="cx1 - cx0" :height="Y(26) - Y(28)" fill="rgba(148,163,184,.07)"/>
          <g v-for="v in chart.ticks" :key="'t' + v"><line :x1="cx0" :x2="cx1" :y1="Y(v)" :y2="Y(v)" stroke="#16304a"/><text :x="cx0 - 8" :y="Y(v) + 4" text-anchor="end" fill="#5f7690" font-size="12">{{ v }}</text></g>
          <line :x1="cx0" :x2="cx1" :y1="Y(28)" :y2="Y(28)" stroke="#fb923c" stroke-dasharray="6 5" stroke-width="1.6"/>
          <line :x1="cx0" :x2="cx1" :y1="Y(26)" :y2="Y(26)" stroke="#38bdf8" stroke-dasharray="6 5" stroke-width="1.6"/>
          <text :x="cx1 - 4" :y="Y(28) - 6" text-anchor="end" fill="#fb923c" font-size="12">28 °C · ON</text>
          <text :x="cx1 - 4" :y="Y(26) + 15" text-anchor="end" fill="#38bdf8" font-size="12">26 °C · OFF</text>
          <path v-if="chart.area" :d="chart.area" fill="url(#scArea)"/>
          <polyline v-if="chart.line" :points="chart.line" fill="none" :stroke="lastHot ? '#fb923c' : '#38bdf8'" stroke-width="3" stroke-linejoin="round" stroke-linecap="round"/>
          <circle v-if="chart.last" :cx="chart.last[0]" :cy="chart.last[1]" r="6" :fill="lastHot ? '#fb923c' : '#38bdf8'" class="dot"/>
          <text v-if="!chart.line" x="340" y="135" text-anchor="middle" fill="#5f7690" font-size="16">En attente des mesures du DHT22…</text>
          <text :x="cx0" y="252" fill="#5f7690" font-size="12">{{ chart.t0 }}</text>
          <text :x="cx1" y="252" text-anchor="end" fill="#5f7690" font-size="12">{{ chart.t1 }}</text>
        </svg>
      </div>
    </section>

    <section class="sc-bottom">
      <div class="sc-card">
        <div class="sc-h"><b>Commandes</b><span>Le mode manuel passe avant les règles</span></div>
        <div class="toggle" :class="{ on: manual }" @click="setMode"><i></i><div><b>Mode manuel</b><small>{{ manual ? 'Les règles automatiques sont suspendues' : 'Les règles R1 à R6 pilotent le système' }}</small></div></div>
        <button class="btn" @click="cmd('barriere', 'ouvrir')">Ouvrir la barrière</button>
        <div class="row">
          <button class="btn cool" :disabled="!manual" @click="cmd('vent', 'on')">Ventilateur ON</button>
          <button class="btn ghost" :disabled="!manual" @click="cmd('vent', 'off')">Ventilateur OFF</button>
        </div>
      </div>
      <div class="sc-card">
        <div class="sc-h"><b>Historique</b><span>10 derniers événements · MySQL</span></div>
        <table class="hist">
          <tr v-for="(e, i) in hist" :key="'h' + i"><td><span class="badge" :class="e.type">{{ e.type }}</span></td><td>{{ e.detail }}</td><td class="when">{{ e.horodatage }}</td></tr>
          <tr v-if="!hist.length"><td colspan="3" class="empty">Aucun événement pour le moment</td></tr>
        </table>
      </div>
    </section>
  </div>
</template>

<script>
export default {
  data () { return { st: {}, clock: '', manual: false, timer: null, cx0: 44, cx1: 628 } },
  computed: {
    etat () { return this.st.etat || {} },
    places () { return Array.isArray(this.etat.places) ? this.etat.places : [false, false, false] },
    libres () { return typeof this.etat.libres === 'number' ? this.etat.libres : 3 },
    taux () { return typeof this.etat.taux === 'number' ? this.etat.taux : 0 },
    temp () { return typeof this.etat.temp === 'number' ? this.etat.temp : null },
    hum () { return typeof this.etat.hum === 'number' ? Math.round(this.etat.hum) : null },
    vent () { return !!this.etat.vent },
    barriere () { return this.st.barriere === 'OUVERTE' },
    prevision () { return this.st.prevision || '—' },
    hist () { return Array.isArray(this.st.historique) ? this.st.historique : [] },
    tauxColor () { return this.taux >= 100 ? '#ef4444' : this.taux >= 60 ? '#fb923c' : '#38bdf8' },
    lastHot () { return this.temp !== null && this.temp > 28 },
    chart () {
      const s = (this.st.serie || []).slice(-60)
      const vals = s.map(p => p.v)
      const min = Math.floor(Math.min(20, ...vals) - 1), max = Math.ceil(Math.max(34, ...vals) + 1)
      const ticks = []; for (let v = Math.ceil(min / 4) * 4; v <= max; v += 4) ticks.push(v)
      const out = { min, max, ticks, line: '', area: '', last: null, t0: '', t1: '' }
      if (s.length < 2) return out
      const X = i => this.cx0 + i / (s.length - 1) * (this.cx1 - this.cx0)
      const Yv = v => 14 + (max - v) / (max - min) * 218
      const pts = s.map((p, i) => [X(i), Yv(p.v)])
      out.line = pts.map(p => p[0].toFixed(1) + ',' + p[1].toFixed(1)).join(' ')
      out.area = 'M' + pts[0][0] + ',232 L' + pts.map(p => p[0].toFixed(1) + ',' + p[1].toFixed(1)).join(' L') + ' L' + pts[pts.length - 1][0] + ',232 Z'
      out.last = pts[pts.length - 1]
      const hm = t => new Date(t).toLocaleTimeString('fr-FR')
      out.t0 = hm(s[0].t); out.t1 = hm(s[s.length - 1].t)
      return out
    }
  },
  watch: {
    msg: {
      handler (m) {
        if (!m || !m.payload || typeof m.payload !== 'object') return
        this.st = m.payload
        if (m.payload.etat && typeof m.payload.etat.auto === 'boolean') this.manual = !m.payload.etat.auto
      },
      immediate: true
    }
  },
  mounted () { this.tick(); this.timer = setInterval(this.tick, 1000) },
  unmounted () { clearInterval(this.timer) },
  methods: {
    Y (v) { const c = this.chart; return 14 + (c.max - v) / (c.max - c.min) * 218 },
    fmt (v) { return v === null || v === undefined ? '—' : Number(v).toFixed(1) },
    tick () { this.clock = new Date().toLocaleTimeString('fr-FR') },
    cmd (topic, payload) { this.send({ topic, payload }) },
    setMode () { this.manual = !this.manual; this.send({ topic: 'mode', payload: this.manual }) }
  }
}
</script>

<style>
body:has(.sc) .v-application, body:has(.sc) .v-main, body:has(.sc) .nrdb-layout--grid { background: #071019 !important; }
body:has(.sc) .v-app-bar { background: #0a1724 !important; color: #e8f0f7 !important; box-shadow: none !important; border-bottom: 1px solid #16304a; }
.nrdb-ui-group:has(.sc), .v-card:has(.sc) { background: transparent !important; box-shadow: none !important; border: 0 !important; padding: 0 !important; }
.sc { --line: #1b3550; --card: #0d1d2e; --mut: #8aa4c0; color: #e8f0f7; font-family: 'Segoe UI', system-ui, sans-serif; display: flex; flex-direction: column; gap: 18px; padding: 6px 2px 24px; }
.sc b { font-weight: 600; }
.sc-top { display: flex; justify-content: space-between; align-items: center; gap: 16px; flex-wrap: wrap; }
.sc-logo { display: flex; align-items: center; gap: 14px; }
.sc-logo b { display: block; font-family: Bahnschrift, 'Segoe UI', sans-serif; font-size: 26px; letter-spacing: .3px; }
.sc-logo b span { color: #38bdf8; }
.sc-logo small { color: var(--mut); font-size: 13px; letter-spacing: 1.5px; text-transform: uppercase; }
.sc-top-r { display: flex; align-items: center; gap: 10px; }
.sc-pill { font-size: 12px; font-weight: 700; letter-spacing: 1.5px; text-transform: uppercase; padding: 7px 12px; border-radius: 999px; border: 1px solid var(--line); background: #0b1a29; color: var(--mut); display: inline-flex; align-items: center; gap: 8px; }
.sc-pill.live { color: #86efac; border-color: rgba(34, 197, 94, .4); }
.sc-pill.live i { width: 8px; height: 8px; border-radius: 50%; background: #22c55e; animation: scPulse 1.6s infinite; }
.sc-pill.ok { color: #7dd3fc; border-color: rgba(56, 189, 248, .4); }
.sc-pill.warn { color: #fdba74; border-color: rgba(251, 146, 60, .5); }
.sc-clock { font-family: Consolas, monospace; font-size: 18px; color: #cfe0f0; padding-left: 6px; }
.sc-alert { display: flex; align-items: center; gap: 12px; padding: 12px 18px; border-radius: 14px; background: linear-gradient(90deg, rgba(239, 68, 68, .22), rgba(239, 68, 68, .06)); border: 1px solid rgba(239, 68, 68, .55); color: #fecaca; font-size: 15px; animation: scGlow 2s infinite; }
.sc-alert b { color: #fff; letter-spacing: 2px; font-family: Bahnschrift, 'Segoe UI', sans-serif; font-size: 17px; }
.sc-alert.crit { background: linear-gradient(90deg, rgba(251, 146, 60, .25), rgba(251, 146, 60, .06)); border-color: rgba(251, 146, 60, .6); color: #fed7aa; }
.sc-card { background: linear-gradient(180deg, #0f2236, #0b1a2a); border: 1px solid var(--line); border-radius: 18px; padding: 18px 20px; box-shadow: 0 12px 40px rgba(0, 0, 0, .25); }
.sc-kpis { display: grid; grid-template-columns: repeat(5, 1fr); gap: 16px; }
.kpi .k { font-size: 12px; color: var(--mut); text-transform: uppercase; letter-spacing: 1.6px; }
.kpi .v { font-family: Bahnschrift, 'Segoe UI', sans-serif; font-size: 44px; font-weight: 700; line-height: 1.1; margin: 6px 0 4px; }
.kpi .v small { font-size: 18px; color: var(--mut); font-weight: 400; }
.kpi .sub { font-size: 13px; color: var(--mut); }
.kpi .prev { margin-top: 4px; } .kpi .prev b { color: #cfe0f0; }
.kpi.ring, .kpi.icon { display: flex; justify-content: space-between; align-items: center; gap: 10px; }
.arc { transition: stroke-dashoffset .8s ease, stroke .4s; }
.grn { color: #22c55e; } .red { color: #ef4444; } .hot { color: #fb923c; } .cool { color: #38bdf8; } .off { color: #94a3b8; }
.slots { display: flex; gap: 8px; margin-top: 8px; }
.slot { flex: 1; display: flex; align-items: center; justify-content: center; gap: 6px; font-size: 12px; font-weight: 700; padding: 7px 0; border-radius: 9px; background: rgba(34, 197, 94, .12); border: 1px solid rgba(34, 197, 94, .45); color: #86efac; }
.slot i { width: 8px; height: 8px; border-radius: 50%; background: #22c55e; box-shadow: 0 0 8px #22c55e; }
.slot.occ { background: rgba(239, 68, 68, .12); border-color: rgba(239, 68, 68, .5); color: #fca5a5; }
.slot.occ i { background: #ef4444; box-shadow: 0 0 8px #ef4444; }
.fan .blades { transform-origin: 40px 40px; }
.fan.spin .blades { animation: scSpin .7s linear infinite; }
.arm { transform-origin: 15px 34px; transition: transform .8s cubic-bezier(.3, .7, .2, 1); }
.arm.open { transform: rotate(-78deg); }
.arm2 { transform-origin: 4px -4px; transition: transform .8s cubic-bezier(.3, .7, .2, 1); }
.arm2.open { transform: rotate(-80deg); }
.sc-main { display: grid; grid-template-columns: 1fr 1.15fr; gap: 16px; }
.sc-bottom { display: grid; grid-template-columns: .8fr 1.35fr; gap: 16px; }
.sc-h { display: flex; justify-content: space-between; align-items: baseline; gap: 10px; margin-bottom: 12px; flex-wrap: wrap; }
.sc-h b { font-family: Bahnschrift, 'Segoe UI', sans-serif; font-size: 18px; }
.sc-h span { font-size: 12px; color: var(--mut); }
.plan, .chart { width: 100%; height: auto; display: block; }
.car { animation: scIn .5s ease; }
.led { filter: drop-shadow(0 0 6px currentColor); }
.dot { animation: scPulseDot 1.6s infinite; }
.toggle { display: flex; align-items: center; gap: 14px; padding: 12px 14px; border-radius: 14px; border: 1px solid var(--line); background: #0a1826; cursor: pointer; margin-bottom: 12px; user-select: none; }
.toggle i { flex: none; width: 46px; height: 26px; border-radius: 999px; background: #1e3a56; position: relative; transition: background .25s; }
.toggle i::after { content: ''; position: absolute; left: 3px; top: 3px; width: 20px; height: 20px; border-radius: 50%; background: #e8f0f7; transition: transform .25s; }
.toggle.on i { background: #fb923c; } .toggle.on i::after { transform: translateX(20px); }
.toggle b { display: block; font-size: 15px; } .toggle small { color: var(--mut); font-size: 12px; }
.sc .btn { width: 100%; border: 0; border-radius: 12px; padding: 13px 16px; font: 600 15px 'Segoe UI', sans-serif; color: #04121f; background: linear-gradient(90deg, #facc15, #fb923c); cursor: pointer; transition: transform .1s, filter .2s, opacity .2s; }
.sc .btn:hover { filter: brightness(1.08); } .sc .btn:active { transform: scale(.98); }
.sc .btn.cool { background: linear-gradient(90deg, #38bdf8, #0ea5e9); }
.sc .btn.ghost { background: #12283f; color: #cfe0f0; border: 1px solid var(--line); }
.sc .btn:disabled { opacity: .35; cursor: not-allowed; }
.sc .row { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-top: 10px; }
.hist { width: 100%; border-collapse: collapse; font-size: 14px; }
.hist td { padding: 9px 8px; border-top: 1px solid #142c44; color: #d6e2ee; }
.hist tr:first-child td { border-top: 0; }
.hist .when { color: var(--mut); font-family: Consolas, monospace; font-size: 12.5px; text-align: right; white-space: nowrap; }
.hist .empty { color: var(--mut); text-align: center; padding: 26px; }
.badge { display: inline-block; min-width: 92px; text-align: center; font-size: 11px; font-weight: 700; letter-spacing: 1.2px; text-transform: uppercase; padding: 4px 10px; border-radius: 999px; background: rgba(56, 189, 248, .14); color: #7dd3fc; }
.badge.alerte { background: rgba(239, 68, 68, .16); color: #fca5a5; }
.badge.ventilateur { background: rgba(251, 146, 60, .16); color: #fdba74; }
.badge.barriere { background: rgba(34, 197, 94, .14); color: #86efac; }
@keyframes scSpin { to { transform: rotate(360deg); } }
@keyframes scPulse { 0% { box-shadow: 0 0 0 0 rgba(34, 197, 94, .7); } 70% { box-shadow: 0 0 0 9px rgba(34, 197, 94, 0); } 100% { box-shadow: 0 0 0 0 rgba(34, 197, 94, 0); } }
@keyframes scPulseDot { 50% { r: 9; opacity: .7; } }
@keyframes scGlow { 50% { box-shadow: 0 0 24px rgba(239, 68, 68, .25); } }
@keyframes scIn { from { opacity: 0; transform: translateY(30px); } }
@media (max-width: 1300px) { .sc-kpis { grid-template-columns: repeat(3, 1fr); } .sc-main, .sc-bottom { grid-template-columns: 1fr; } }
@media (max-width: 700px) { .sc-kpis { grid-template-columns: 1fr 1fr; } }
</style>
