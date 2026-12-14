<script setup>
import {
  ElAlert, ElButton, ElCard, ElIcon, ElRadioButton, ElRadioGroup, ElTable, ElTableColumn,
  ElTooltip
} from 'element-plus'
import { computed, ref } from 'vue'
import { api, yuan } from '../api'
import { useData } from '../useData'

const { data, loading, load, error } = useData(() => api.get('/stats'))
const metrics = [
  ['会员总数', 'members', 'User', '/members', '#337ecc'],
  ['今日排课', 'todaySessions', 'Calendar', '/schedules', '#0e9884'],
  ['待签到预约', 'pendingBookings', 'Tickets', '/bookings', '#df8720'],
  ['累计购课收入', 'revenue', 'Wallet', '/accounts', '#8063ce']
]
const actions = [
  ['新增会员', 'UserFilled', '/members?action=add'],
  ['充值购课', 'Wallet', '/accounts'],
  ['新增排课', 'Calendar', '/schedules?action=add'],
  ['课程预约', 'Tickets', '/bookings?action=add'],
  ['添加教练', 'Avatar', '/coaches?action=add'],
  ['添加课程', 'Reading', '/courses?action=add']
]
const kind = ref('sales')
const series = computed(() => data.value.daily?.map(d => d[kind.value]) || [])
const peak = computed(() => Math.max(...series.value, 0))
const scale = computed(() => Math.ceil(peak.value / 4) * 4 || 100)
const points = computed(() => series.value.map((v, i) => [i * 100, 144 - v / scale.value * 140]))
const sum = computed(() => series.value.reduce((a,b) => a+b, 0))
</script>

<template>
  <div class="dashboard" v-loading="loading">
    <el-alert v-if="error" type="error" :closable="false" :title="error">
      <el-button link type="primary" @click="load">重新加载</el-button>
    </el-alert>
    <div class="metrics">
      <router-link v-for="[name,key,icon,path,color] in metrics" :key="key" :to="path" class="metric" :style="{color}">
        <el-icon><component :is="icon" /></el-icon>
        <div><span>{{ name }}</span><b>{{ data[key] == null ? '—' : key === 'revenue' ? yuan(data[key]) : data[key] }}</b></div>
      </router-link>
    </div>

    <div class="overview">
      <el-card shadow="never">
        <div class="toolbar">
          <span class="card-title">近 7 日资金趋势</span>
          <el-radio-group v-model="kind" size="small">
            <el-radio-button value="sales">购课收入</el-radio-button>
            <el-radio-button value="deposits">充值金额</el-radio-button>
          </el-radio-group>
        </div>
        <div class="chart-total">合计 <strong>{{ yuan(sum) }}</strong></div>
        <div class="chart">
          <div v-for="i in 5" :key="i" class="tick" :style="{top:(i-1)*25+'%'}">
            <span>{{ scale * (5-i)/4 }}</span>
          </div>
          <svg viewBox="0 0 600 148" preserveAspectRatio="none" aria-hidden="true">
            <defs><linearGradient id="area" x2="0" y2="1">
              <stop stop-color="#409eff" stop-opacity=".25" /><stop offset="1" stop-color="#409eff" stop-opacity=".02" />
            </linearGradient></defs>
            <polygon v-if="points.length" :points="'0,144 '+points.join(' ')+' 600,144'" fill="url(#area)" />
            <polyline :points="points.join(' ')" vector-effect="non-scaling-stroke" stroke="#409eff" stroke-width="2.5" fill="none" />
          </svg>
          <span v-if="!peak" class="chart-empty">近 7 日暂无{{ kind === 'sales' ? '购课' : '充值' }}记录</span>
          <div v-for="(d,i) in data.daily" :key="d.day" class="day" :style="{left:i/6*100+'%'}">
            <el-tooltip :content="d.day + '  ' + yuan(d[kind])">
              <button class="dot" :style="{bottom:d[kind]/scale*100+'%'}" :aria-label="d.day + yuan(d[kind])" />
            </el-tooltip>
            <span>{{ d.day.slice(5).replace('-', '/') }}</span>
          </div>
        </div>
      </el-card>
      <el-card shadow="never">
        <span class="card-title">快捷操作</span>
        <div class="shortcuts">
          <router-link v-for="[name,icon,path] in actions" :key="path" :to="path">
            <el-icon><component :is="icon" /></el-icon>{{ name }}
          </router-link>
        </div>
      </el-card>
    </div>

    <div class="overview lists">
      <el-card shadow="never">
        <div class="toolbar">
          <span class="card-title">近期课表</span>
          <router-link to="/schedules">全部排课 <el-icon><ArrowRight /></el-icon></router-link>
        </div>
        <el-table :data="data.upcoming || []" empty-text="暂无进行中或即将开始的课程">
          <el-table-column label="上课时间" width="122"><template #default="{ row }">{{ row.starts.slice(5) }}</template></el-table-column>
          <el-table-column prop="courseName" label="课程" min-width="106" />
          <el-table-column prop="coachName" label="教练" />
          <el-table-column prop="venueName" label="场地" />
          <el-table-column label="预约人数" width="95">
            <template #default="{row}">{{ row.booked }} / {{ row.seats }}</template>
          </el-table-column>
        </el-table>
      </el-card>
      <el-card shadow="never">
        <div class="toolbar">
          <span class="card-title">最近购课</span>
          <router-link to="/accounts">全部记录 <el-icon><ArrowRight /></el-icon></router-link>
        </div>
        <el-table :data="data.recentPurchases || []" empty-text="暂无购课记录">
          <el-table-column prop="memberName" label="会员" />
          <el-table-column prop="courseName" label="课程" min-width="94" />
          <el-table-column prop="units" label="课时" width="60" />
          <el-table-column label="实付" align="right" min-width="94">
            <template #default="{row}">{{ yuan(row.total) }}</template>
          </el-table-column>
        </el-table>
      </el-card>
    </div>
  </div>
</template>
