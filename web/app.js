const $ = s => document.querySelector(s)
const paths = {
  mesh:'M8 6h8M7 9l4 7M17 9l-4 7 M8 6a3 3 0 1 1-6 0 3 3 0 1 1 6 0 M22 6a3 3 0 1 1-6 0 3 3 0 1 1 6 0 M15 19a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
  clock:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M12 6v6l4 2',
  bulb:'M9 18h6m-5 3h4M9 15c0-3-4-3-4-7a7 7 0 0 1 14 0c0 4-4 4-4 7Z',
  sun:'M17 12a5 5 0 1 1-10 0 5 5 0 1 1 10 0M12 1v3m0 16v3M1 12h3m16 0h3M4 4l2 2m12 12 2 2M4 20l2-2M18 6l2-2',
  usb:'M8 3v5m8-5v5M5 8h14v3a7 7 0 0 1-14 0ZM12 18v4',
  trash:'M3 6h18M9 6V3h6v3M6 6l1 15h10l1-15M10 10v7m4-7v7',
  log:'M3 5h1m4 0h13M3 12h1m4 0h13M3 19h1m4 0h13',
  wifi:'M2 8q10-9 20 0M5 12q7-6 14 0M9 16q3-3 6 0M12 20h.01',
  check:'M4 12l5 5L20 6',power:'M12 2v10M6 5a9 9 0 1 0 12 0',
  lost:'M5 5l14 14M19 5 5 19'
}
function icon(key,size=20){
  return `<svg width="${size}" height="${size}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-linecap="round" stroke-linejoin="round" stroke-width="1.8"><path d="${paths[key]}"/></svg>`
}
document.querySelectorAll('[data-icon]').forEach(e=>e.innerHTML=icon(e.dataset.icon))
const colors={BLUE:['Синий','#569aff'],GREEN:['Зелёный','#4ce39d'],RED:['Красный','#ff656f'],OFF:['Выключить','#a1afc1']}
const palette=['#55e7c5','#b095ff','#ffbf61','#60b6ff','#ff728c']
const clock=()=>new Date().toLocaleTimeString('ru-RU')
const dialog=$('dialog')
let demo=false, current={}, history=[], hiddenEvent='', previous='', lastSecond=0
const nodeNumbers=new Map()
const label=id=>String(nodeNumbers.get(id)).padStart(2,'0')
const series=id=>palette[(nodeNumbers.get(id)-1)%palette.length]
const fake={nodes:{101:1650,102:1300},color:'BLUE',events:[[clock(),'join','Подключён 102'],[clock(),'join','Подключён 101']]}
const pins=Array.from({length:15},(_,i)=>`<rect x="1" y="${11+9*i}" width="9" height="4" rx="1"/><rect x="90" y="${11+9*i}" width="9" height="4" rx="1"/>`).join('')
const board=`<svg viewBox="0 0 100 160" aria-label="ESP32">
<g fill="#bcc7cb">${pins}</g>
<rect x="7" y="3" width="86" height="150" rx="8" fill="#081720" stroke="#48707b" stroke-width="2"/>
<g fill="#243b46" stroke="#8cacb3" stroke-width=".7">${pins.replaceAll('x="1"', 'x="11"').replaceAll('x="90"', 'x="80"')}</g>
<path d="M25 31V12h7v13h7V12h7v13h7V12h7v13h7V12h8v20" fill="none" stroke="#ccae78" stroke-width="2.5"/>
<rect x="23" y="31" width="54" height="58" rx="3" fill="#b2c1c9" stroke="#e1e8e9" stroke-width="2"/>
<path d="M26 34h48L26 85" fill="#ffffff" opacity=".16"/>
<text x="50" y="61" font-size="13" fill="#344453" font-weight="900" text-anchor="middle">ESP32</text>
<path d="M34 68h32M34 72h18" stroke="#687888"/>
<g stroke="#537382" fill="#1a2935"><rect x="35" y="99" width="25" height="23" rx="2"/><path d="M41 99V89m6 10v-10m6 10v-10m-6 33v12m6-12v12M23 104h12m-12 6h12m-12 6h12"/></g>
<g stroke="#78878f" fill="#304151"><rect x="18" y="130" width="14" height="14"/><rect x="68" y="130" width="14" height="14"/></g>
<rect x="38" y="135" width="24" height="23" rx="3" fill="#a8b7c5"/><path d="M41 154h18" stroke="#213040" stroke-width="3"/>
<circle cx="71" cy="105" r="5" fill="var(--led)" style="filter:drop-shadow(0 0 5px var(--led))"/></svg>`
const keys=Object.keys(colors)
$('#keys').innerHTML=keys.map((key,i)=>`<button style="--c:${colors[key][1]}" aria-pressed="false">${i===3?icon('power',17):'<i></i>'}${colors[key][0]}<b>${icon('check',18)}</b><kbd>B${i+1}</kbd></button>`).join('')
const buttons=[...$('#keys').children]
async function request(path,data){
  const res=await fetch('/'+path,data===undefined?{}:{method:'POST',headers:{'X-Mesh':'1'},body:data})
  const result=await res.json()
  if(!res.ok) throw Error(result.error)
  return result
}
function warning(text){
  $('#warning').hidden=!text
  $('#warning').textContent=text
}
async function press(i){
  if(buttons[i].disabled)return
  if(demo){
    fake.color=keys[i]
    fake.events.unshift([clock(),keys[i],'Узел 101'])
    fake.events.length=Math.min(fake.events.length,60)
    render(fake)
  }else{
    try{await request('key',String(i+1))}catch(e){warning(e.message)}
  }
}
buttons.forEach((b,i)=>b.onclick=()=>press(i))
document.addEventListener('keydown',e=>{
  if(!dialog.open&&!e.repeat&&!e.ctrlKey&&!e.altKey&&/^[1-4]$/.test(e.key))press(+e.key-1)
})
function drawEvents(){
  const lines=[]
  for(const entry of current.events||[]){
    if(JSON.stringify(entry)===hiddenEvent) break
    const [t,kind,msg]=entry
    const c=colors[kind]
    const display=msg.replace(/Узел (\d+)/, (str,id)=>nodeNumbers.has(id)?'Узел '+label(id):str)
    const title=c?display+' · '+(kind==='OFF'?'Выключено':c[0]):msg
    const symbol=c?'bulb':kind==='join'?'wifi':kind
    lines.push(`<div class="event"><span style="color:${c?.[1]||(kind==='lost'?'#ff7b75':'#58e5c3')}">${icon(symbol,17)}</span>${title}<time>${t}</time></div>`)
  }
  const html=lines.join('')||'<p class="empty">Пока нет событий</p>'
  if($('#events').innerHTML!==html)$('#events').innerHTML=html
}
$('#clear').onclick=()=>{hiddenEvent=JSON.stringify(current.events?.[0]);drawEvents()}
function render(data){
  current=data
  const ids=Object.keys(data.nodes)
  ids.forEach(id=>{if(!nodeNumbers.has(id))nodeNumbers.set(id,nodeNumbers.size+1)})
  ids.sort((a,b)=>nodeNumbers.get(a)-nodeNumbers.get(b))
  const n=ids.length
  $('#mode').textContent=demo?'Демо':n?'В сети':'Нет данных'
  $('#mode').style.color=demo?'#ffc16d':n?'':'#a4afc5'
  $('#port').textContent=data.port?.split('/').pop()||'Подключить'
  $('#count').textContent='Узлов: '+n
  $('#radio').textContent='ESP-NOW'
  $('#link').textContent=demo?'Симуляция':data.port||'USB отключён'
  warning(data.error||(data.port&&!n?'Жду данные ESP32. Проверь прошивку и выбранный порт.':''))
  document.documentElement.style.setProperty('--led',data.color&&data.color!=='OFF'?colors[data.color]?.[1]:'#475462')
  buttons.forEach((b,i)=>{
    b.disabled=!n
    b.classList.toggle('active',keys[i]===data.color)
    b.setAttribute('aria-pressed',keys[i]===data.color)
  })
  const signature=ids.join(',')
  if(previous!==signature||!$('#boards').childElementCount){
    previous=signature
    $('#boards').classList.toggle('many',n>2)
    const bridge=`<div class="bridge">${icon('wifi')}<label>ESP-NOW</label></div>`
    $('#boards').innerHTML=ids.map((id,i)=>`<div class="device">${board}<div class="name">Узел ${label(id)}</div><div class="id">${id}</div></div>`).join(n===2?bridge:'')||'<div class="empty">Подключи ESP32 или выбери деморежим</div>'
  }
  $('#legend').innerHTML=ids.map((id,i)=>`<span style="--series:${series(id)}">Узел ${label(id)} <b>${data.nodes[id]}</b></span>`).join('')+'<span style="display:inline;color:#94a5b8;font-size:12px">АЦП</span>'
  drawEvents()
  const now=Math.floor(Date.now()/1000)
  if(lastSecond!==now){
    if(!demo&&data.port&&history.length===0){
      const cache=JSON.parse(sessionStorage.getItem(data.port)||'[]')
      history=cache.filter(([t])=>now-t<=900&&t<now)
    }
    lastSecond=now
    history.push([now,{...data.nodes}])
    history=history.filter(([t])=>now-t<=900)
    if(!demo&&data.port)sessionStorage.setItem(data.port,JSON.stringify(history))
    draw()
  }
}
function draw(){
  const canvas=$('canvas'),ctx=canvas.getContext('2d')
  const width=canvas.clientWidth,height=canvas.clientHeight,d=devicePixelRatio
  canvas.width=width*d;canvas.height=height*d;ctx.scale(d,d)
  const duration=+$('#range').value, now=Math.floor(Date.now()/1000)
  const points=history.filter(([t])=>t>=now-duration)
  const values=points.flatMap(([,nodes])=>Object.values(nodes))
  const min=values.length?Math.max(0,Math.floor((Math.min(...values)-40)/50)*50):0
  const max=values.length?Math.min(4095,Math.ceil((Math.max(...values)+40)/50)*50):4095
  const x=t=>44+(width-54)*(1-(now-t)/duration)
  const y=v=>10+(height-40)*(max-v)/(max-min)
  ctx.font='11px monospace'
  ctx.fillStyle='#91a4b9';ctx.strokeStyle='#2b3544'
  for(let i=0;i<=4;i++){
    const val=min+(max-min)*i/4
    ctx.fillText(Math.round(val),2,y(val)+4)
    ctx.beginPath();ctx.moveTo(44,y(val));ctx.lineTo(width-10,y(val));ctx.stroke()
    const t=now-duration+i*duration/4
    if(width<400&&i%2)continue
    ctx.textAlign=i===4?'right':'left'
    ctx.fillText(i===4?'Сейчас':new Date(t*1000).toLocaleTimeString('ru-RU').slice(duration===60?3:0,duration===60?8:5),x(t),height-5)
    ctx.textAlign='left'
  }
  Object.keys(current.nodes||{}).forEach((id,i)=>{
    ctx.strokeStyle=ctx.fillStyle=series(id);ctx.lineWidth=2.4;ctx.lineJoin='round'
    let last=0
    ctx.beginPath()
    for(const [t,nodes] of points){
      if(nodes[id]===undefined)continue
      if(t-last>1)ctx.moveTo(x(t),y(nodes[id]))
      else ctx.lineTo(x(t),y(nodes[id]))
      last=t
    }
    ctx.stroke()
    ctx.beginPath();ctx.arc(x(now),y(current.nodes[id]),3.5,0,2*Math.PI);ctx.fill()
  })
}
$('#range').onchange=draw
window.addEventListener('resize',draw)
async function selectPort(port){
  try{
    await request(port&&port!=='demo'?'connect':'disconnect',port==='demo'?'':port)
    demo=port==='demo'
    history=[];hiddenEvent='';lastSecond=0;nodeNumbers.clear();previous=''
    dialog.close()
    render(demo?fake:await request('state'))
  }catch(e){
    $('#error').textContent=e.message.includes('Permission denied')?
      'Нужен доступ. В терминале выполни sudo setfacl -m u:$USER:rw '+port:e.message
  }
}
$('#demo').onclick=()=>selectPort('demo')
$('#usb').onclick=async()=>{
  $('#ports').replaceChildren()
  $('#error').textContent=''
  dialog.showModal()
  try{
    const ports=await request('ports')
    if(!ports.length)$('#error').textContent='USB-порты не найдены'
    for(const port of ports){
      const b=document.createElement('button')
      b.textContent=(port===current.port?'Переподключить ':'')+port
      b.onclick=()=>selectPort(port)
      $('#ports').append(b)
    }
    if(current.port){
      const b=document.createElement('button')
      b.textContent='Освободить порт'
      b.onclick=()=>selectPort('')
      $('#ports').append(b)
    }
  }catch(e){$('#error').textContent=e.message}
}
async function tick(){
  $('.title time').textContent=clock()
  try{
    if(demo){
      const t=Date.now()/1000
      fake.nodes[101]=Math.round(1600+90*Math.sin(t/4)+Math.random()*35)
      fake.nodes[102]=Math.round(1400+110*Math.cos(t/6)+Math.random()*30)
      render(fake)
    }else{
      const data=await request('state')
      if(!demo)render(data)
    }
  }catch(e){
    render({nodes:{},events:[],error:'Нет связи с локальной панелью. Запусти ./dashboard'})
  }
  setTimeout(tick, demo?1000:350)
}
tick()
