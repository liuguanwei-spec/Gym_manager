import {chromium} from 'playwright-core'
import {spawn, execFileSync} from 'node:child_process'
import {mkdtempSync, rmSync} from 'node:fs'
import {tmpdir} from 'node:os'
import {join} from 'node:path'
import {randomBytes} from 'node:crypto'
import {once} from 'node:events'
import assert from 'node:assert/strict'
// 从项目根目录运行, 使用临时数据库, 退出后自动清理.
const port=21200+process.pid%5000
const host='http://127.0.0.1:'+port
const root=mkdtempSync(join(tmpdir(),'gym-ui-'))
const db=join(root,'test.db')
const password=randomBytes(20).toString('hex')
execFileSync('./build/main',['--create-admin','tester',db],{input:password+'\n'})
const server=spawn('./build/main',[String(port),db],{stdio:['ignore','pipe','inherit']})
let browser,p
try {
 await Promise.race([once(server.stdout,'data'),once(server,'exit').then(()=>{throw Error('startup')})])
 browser=await chromium.launch({channel:'chrome',headless:true})
 p=await browser.newPage({viewport:{width:1500,height:950}})
 p.setDefaultTimeout(4500)
 const errors=[]
 p.on('pageerror',err=>errors.push(err.message))
 p.on('response',r=>{if(r.status()>=400)errors.push(r.status()+' '+r.url())})
 const goto=async path=>{await p.goto(host+path);await p.waitForSelector('.el-card');await p.locator('.el-loading-mask').first().waitFor({state:'hidden'})}
 const btn=(name,root=p)=>root.getByRole('button',{name,exact:true}).click()
 const dialog=p.locator('.el-dialog:visible')
 const select=async(n,label)=>{await dialog.locator('.el-select').nth(n).click();await p.locator('.el-select-dropdown__item:visible').filter({hasText:label}).first().click()}
 async function save(name){
   await btn(name,dialog)
   await dialog.waitFor({state:'hidden'})
   await p.locator('.el-loading-mask').first().waitFor({state:'hidden'})
 }
 async function add(path,name,values,opt){
   await goto(path)
   await btn('新增'+name)
   const inputs=dialog.locator('.el-input__inner')
   for(const [i,v] of values.entries())await inputs.nth(i).fill(v)
   if(opt)await select(0,opt)
   await save('保存')
   console.log(name,'OK')
 }
 await goto('/')
 await p.getByText('探索课程与场地').waitFor()
 await goto('/coaches?action=add')
 assert.equal(await p.locator('.el-dialog:visible').count(),0)
 assert.equal(await p.getByText('电话',{exact:true}).count(),0)
 await goto('/members')
 await p.waitForURL('**/login**')
 await p.getByPlaceholder('管理员用户名').fill('tester')
 await p.getByPlaceholder('请输入密码').fill(password)
 await btn('登录')
 await p.waitForURL(host + '/members')
 await p.getByRole('button',{name:'退出登录'}).waitFor()
 await add('/member-types','会员类型',['1','九折','90'])
 await add('/coaches','教练',['C1','林教练','13700000000','ID1'])
 await add('/venues','场地',['V1','瑜伽室','12'])
 await add('/courses','课程',['K1','瑜伽','10'],'林教练')
 await add('/members','会员',['测试会员','13800000000','ID2','10'],'九折')
 await btn('账户')
 await btn('账户充值')
 await dialog.getByPlaceholder('最多两位小数').fill('20')
 await save('确认充值')
 await btn('购买课程')
 await select(1,'瑜伽')
 await save('确认购课')
 await p.getByText('¥21.00',{exact:true}).first().waitFor()
 console.log('充值购课 OK')
 await goto('/schedules')
 await btn('新增排课')
 await select(0,'瑜伽')
 await select(2,'瑜伽室')
 const fmt=d=>new Date(d-new Date().getTimezoneOffset()*60000).toISOString().slice(0,16).replace('T',' ')
 const dates=dialog.getByPlaceholder('选择日期与时间')
 for(let i=0;i<2;i++){await dates.nth(i).fill(fmt(Date.now()+3600000*(i+1)));await dates.nth(i).press('Enter')}
 await save('确认排课')
 await btn('编辑')
 await save('保存')
 console.log('排课 OK')
 const post=async (path,data)=>{const r=await p.request.post(host+'/api'+path,{data});assert.equal(r.status(),200,await r.text());return r.json()}
 // 通过接口创建即将开始的场次, 无需等到下一整分钟.
 const start=Date.now()+14000
 const time=d=>new Date(d-new Date().getTimezoneOffset()*60000).toISOString().slice(0,19).replace('T',' ')
 const session=await post('/schedules',{courseNum:'K1',venueId:'V1',seats:2,starts:time(start),ends:time(start+600000)})
 await goto('/bookings?sessionId='+session.sessionId)
 await select(0,'测试会员')
 await save('确认预约')
 await p.getByText('待签到',{exact:true}).first().waitFor()
 await p.getByRole('button',{name:'签到',exact:true}).waitFor({timeout:18000})
 await btn('签到')
 await btn('确定')
 await p.getByText('已签到',{exact:true}).first().waitFor()
 const credits=await (await p.request.get(host+'/api/credits')).json()
 assert.equal(credits[0].remaining,0)
 await goto('/')
 await btn('退出登录')
 await p.getByText('探索课程与场地').waitFor()
 await goto('/coaches')
 await p.getByText('林教练',{exact:true}).first().waitFor()
 assert.equal(await p.getByText('13700000000').count(),0)
 assert.equal(await p.getByRole('button',{name:'新增教练'}).count(),0)
 assert.deepEqual(errors,[])
 console.log('9 pages + attendance PASS')
} catch(e){console.error(e.message); if(p)console.log((await p.locator('body').innerText()).slice(-600));process.exitCode=1}
finally{if(browser)await browser.close();server.kill();rmSync(root,{recursive:true,force:true})}
