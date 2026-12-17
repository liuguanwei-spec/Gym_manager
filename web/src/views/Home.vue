<script setup>
import { ElCard, ElIcon, ElAlert, ElEmpty } from 'element-plus'
import { computed } from 'vue'
import { api } from '../api'
import { useData } from '../useData'
import { useClock } from '../useClock'
import { pages } from '../router'

const now = useClock()
const { data, loading, error } = useData(() => api.get('/schedules'), [])
const upcoming = computed(() => data.value.filter(s => s.starts > now.value).slice(0, 5))
</script>

<template>
  <section class="dashboard">
    <el-card shadow="never">
      <h2>探索课程与场地</h2>
      <p>查看上课时间、授课教练和会员折扣。报名与预约请联系前台。</p>
      <div class="shortcuts">
        <router-link v-for="page in pages.filter(p => p.public)" :key="page.path" :to="page.path">
          <el-icon><component :is="page.icon" /></el-icon>{{ page.name }}
        </router-link>
      </div>
    </el-card>
    <el-card shadow="never" v-loading="loading">
      <div class="toolbar"><strong>即将开课</strong><router-link to="/schedules">全部排课 →</router-link></div>
      <el-alert v-if="error" :title="error" type="error" />
      <el-empty v-else-if="!loading && !upcoming.length" description="暂无即将开课的场次" />
      <div class="lesson" v-for="s in upcoming" :key="s.sessionId">
        <strong>{{ s.courseName }}</strong>
        <span>{{ s.starts.slice(0,16) }}</span>
        <span>{{ s.coachName }} · {{ s.venueName }}</span>
        <span>{{ s.booked >= s.seats ? '已满员' : '余 ' + (s.seats - s.booked) + ' 位' }}</span>
      </div>
    </el-card>
  </section>
</template>

<style scoped>
h2 { margin: 0; font-size: 22px; }
p, .lesson { color: #687589; font-size: 14px; }
.shortcuts { grid-template-columns: repeat(auto-fit, minmax(125px, 1fr)); }
.toolbar a { color: #337ecc; font-size: 14px; }
.lesson { display: grid; grid-template-columns: repeat(auto-fit, minmax(155px, 1fr)); gap: 10px; margin-top: 18px; padding-top: 16px; border-top: 1px solid #ebeef5; }
.lesson strong { color: #263347; }
</style>
