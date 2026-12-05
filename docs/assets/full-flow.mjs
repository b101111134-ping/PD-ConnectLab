export const ITEMS=['環境','開機畫面','備物與液袋','手部衛生','卡匣','引流管定位','自我測試','加溫袋配對','補充袋配對','管夾','排氣完成','病人端管路','勾環定位','拔保護件','拔拉環','旋合','人工確認','模擬療程完成','分離與保護件確認','收尾'];
export const BOUNDARIES=[4,7,12,17,20];
export class FullFlow {constructor(){this.progress=0}choose(index){if(index!==this.progress||index>=20)return false;this.progress++;return true}reset(){this.progress=0}get stage(){return Math.min(BOUNDARIES.findIndex(x=>this.progress<x)+1||5,5)}}
if(typeof document!=='undefined'){
 const flow=new FullFlow(),root=document.getElementById('flow-sections');let start=0;
 BOUNDARIES.forEach((end,stage)=>{const h=document.createElement('h2');h.className='flow-stage';h.textContent=`階段 ${stage+1} / 事件 ${start+1}–${end}`;const list=document.createElement('div');list.className='flow-list';for(let i=start;i<end;i++){const b=document.createElement('button');b.dataset.index=i;const n=document.createElement('b');n.textContent=String(i+1).padStart(2,'0');const label=document.createElement('span');label.textContent=ITEMS[i];b.append(n,label);b.onclick=()=>{flow.choose(i);render()};list.append(b)}root.append(h,list);start=end});
 function render(){document.querySelectorAll('[data-index]').forEach(b=>{const i=Number(b.dataset.index);b.disabled=i!==flow.progress;b.className=i<flow.progress?'done':i===flow.progress?'current':''});document.getElementById('flow-status').textContent=`${flow.progress} / 20 · 階段 ${flow.stage} / 5`;document.getElementById('flow-result').textContent=flow.progress===20?'20 項情境事件完成 · 仍未評核':'尚未完成 · 未評核'}
 document.getElementById('flow-reset').onclick=()=>{flow.reset();render()};render();
}
