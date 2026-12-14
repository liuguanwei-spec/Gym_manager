<script setup>
import {
  ElAside, ElButton, ElConfigProvider, ElContainer, ElHeader, ElIcon, ElMain, ElMenu, ElMenuItem
} from 'element-plus'
import zhCn from 'element-plus/es/locale/lang/zh-cn'
import { ref } from 'vue'
import { pages } from './router'
const expanded = ref(false)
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
        <el-menu-item v-for="p in pages" :key="p.path" :index="p.path">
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
      </el-header>
      <el-main class="main">
        <router-view v-slot="{ Component }">
          <component :is="Component" :key="$route.path" />
        </router-view>
      </el-main>
    </el-container>
  </el-container>
  </el-config-provider>
</template>
