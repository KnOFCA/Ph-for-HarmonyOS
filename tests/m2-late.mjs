import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
const read = name => JSON.parse(readFileSync('.sdd/m2-tap/'+name+'.json','utf8'))
const run = read('synthetic-late')
assert.equal(run.origin, 'HDC uitest')
assert.equal(run.hap,read('device-fixed').hap)
const screen = /^结算 +手打 +FAST +(\d+) 分 +最大连击 (\d+) +P (\d+) +G (\d+) +Miss (\d+) +早 (\d+) +晚 (\d+)$/.exec(run.screen)
assert.ok(screen)
const [score,best,p,g,miss,early,late] = screen.slice(1).map(Number)
assert.equal(p+g+miss,68)
assert.equal(score,Math.floor(1000000*(10*p+7*g)/680))
assert.ok(best>0 && best<=p+g && early+late<=p+g && late>0)
assert.ok(run.log.includes(`finish mode=20 score=${score} p=${p} g=${g} miss=${miss} late=0 frame=`))
console.log('HDC synthetic inputs only',run.screen)
