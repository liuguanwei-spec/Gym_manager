<script setup>
import {
  ElAside, ElButton, ElConfigProvider, ElContainer, ElHeader, ElIcon, ElMain, ElMenu, ElMenuItem
} from 'element-plus'
import zhCn from 'element-plus/es/locale/lang/zh-cn'
import { computed, ref } from 'vue'
import { ElMessage } from 'element-plus'
import { useRouter } from 'vue-router'
import { username, isAdmin, logout, refreshAuth } from './auth'
import { pages } from './router'
const expanded = ref(false)
const router = useRouter()
const menu = computed(() => pages.filter(p => isAdmin.value ? !p.guest : p.public || p.guest))
async function signOut() {
  try {
    await logout()
    await router.replace('/')
  } catch (error) {
    ElMessage.error(error.message)
  }
}

// 其他标签页退出或会话到期后清除已加载的管理视图.
async function syncSession() {
  if (!isAdmin.value) return
  try {
    await refreshAuth()
    if (!isAdmin.value) router.replace('/')
  } catch {
    username.value = ''
    router.replace('/login')
  }
}
window.addEventListener('focus', syncSession)
setInterval(syncSession, 60000)
const today = new Date().toLocaleDateString('zh-CN', {year:'numeric', month:'long', day:'numeric', weekday:'long'})
</script>

<template>
  <el-config-provider :locale="zhCn">
  <el-container class="layout">
    <div v-if="expanded" class="shade" @click="expanded = false" />
    <el-aside width="220px" class="aside" :class="{ expanded }">
      <div class="brand">
        <el-icon :size="22"><Trophy /></el-icon>
        <span>健身房管理系统</span>
      </div>
      <el-menu router @select="expanded = false" :default-active="$route.path" background-color="#1f2937" text-color="#cbd5e1"
               active-text-color="#ffffff">
        <el-menu-item v-for="p in menu" :key="p.path" :index="p.path">
          <el-icon><component :is="p.icon" /></el-icon>
          <span>{{ p.name }}</span>
        </el-menu-item>
      </el-menu>
    </el-aside>
    <el-container>
      <el-header class="header">
        <el-button class="toggle" text icon="Menu" aria-label="导航菜单" @click="expanded = !expanded" />
        <h2>{{ $route.meta.title }}</h2>
        <span class="today"><el-icon><Calendar /></el-icon>{{ today }}</span>
        <div class="identity">
          <template v-if="isAdmin">
            <span>{{ username }}</span>
            <el-button @click="signOut">退出登录</el-button>
          </template>
          <el-button v-else-if="$route.path !== '/login'" type="primary" plain @click="router.push('/login')">管理员登录</el-button>
        </div>
      </el-header>
      <el-main class="main">
        <router-view v-slot="{ Component }">
          <component v-if="!$route.meta.admin || isAdmin" :is="Component" :key="$route.path + username" />
        </router-view>
      </el-main>
    </el-container>
  </el-container>
  </el-config-provider>
</template>
