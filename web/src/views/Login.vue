<script setup>
import { ref } from 'vue'
import { useRouter, useRoute } from 'vue-router'
import { ElCard, ElForm, ElFormItem, ElInput, ElButton, ElAlert } from 'element-plus'
import { login } from '../auth'

const router = useRouter()
const route = useRoute()
const name = ref('')
const password = ref('')
const error = ref('')
const busy = ref(false)

async function submit() {
  if (busy.value) return
  busy.value = true
  error.value = ''
  try {
    await login(name.value.trim(), password.value)
    const target = router.getRoutes().find(r => r.meta.admin && r.path === route.query.next)
    await router.replace(target?.path || '/dashboard')
  } catch (e) {
    error.value = e.message
    password.value = ''
  } finally {
    busy.value = false
  }
}
</script>

<template>
  <el-card class="login" shadow="never">
    <h2>管理员登录</h2>
    <el-alert v-if="error" :title="error" type="error" :closable="false" />
    <el-form label-position="top" @submit.prevent="submit">
      <el-form-item label="用户名">
        <el-input v-model="name" autocomplete="username" placeholder="管理员用户名" />
      </el-form-item>
      <el-form-item label="密码">
        <el-input v-model="password" type="password" autocomplete="current-password" placeholder="请输入密码" show-password />
      </el-form-item>
      <el-button class="full" type="primary" native-type="submit" :loading="busy"
                 :disabled="!name.trim() || !password">登录</el-button>
    </el-form>
    <router-link to="/">返回访客首页</router-link>
  </el-card>
</template>

<style scoped>
.login { max-width: 390px; margin: 8vh auto; padding: 10px; }
h2 { margin: 0 0 20px; font-size: 21px; }
.el-alert { margin-bottom: 16px; }
a { display: block; margin-top: 22px; text-align: center; font-size: 14px; color: #337ecc; }
</style>
