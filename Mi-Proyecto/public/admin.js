document.addEventListener('DOMContentLoaded', async () => {
  let usuarios = [];
  let modoEdicion = false;

  const alerta = document.getElementById('alerta');
  const tbody = document.getElementById('tabla-usuarios-body');
  const form = document.getElementById('form-usuario');

  function mostrarAlerta(mensaje, tipo) {
    alerta.textContent = mensaje;
    alerta.style.display = 'block';
    alerta.style.padding = '1rem';
    alerta.style.margin = '1rem 0';
    alerta.style.borderRadius = '8px';
    alerta.style.background = tipo === 'error' ? '#ffebee' : '#e8f5e9';
    alerta.style.color = tipo === 'error' ? '#c62828' : '#2e7d32';
    setTimeout(() => { alerta.style.display = 'none'; }, 5000);
  }

  try {
    const res = await fetch('/api/perfil', { credentials: 'include' });
    if (res.status === 401) { window.location.href = '/index.html'; return; }
    const perfil = await res.json();
    if (perfil.rol !== 'admin') { window.location.href = '/panel.html'; return; }
    document.getElementById('admin-nombre').textContent = `Admin: ${perfil.usuario}`;
  } catch (e) {
    window.location.href = '/index.html';
    return;
  }

  async function cargarUsuarios() {
    try {
      const res = await fetch('/api/usuarios', { credentials: 'include' });
      if (!res.ok) throw new Error('Error al cargar');
      usuarios = await res.json();
      renderizarTabla();
    } catch (error) {
      mostrarAlerta('Error al conectar con el servidor', 'error');
    }
  }

  function renderizarTabla() {
    const busqueda = document.getElementById('busqueda');
    const filtro = busqueda ? busqueda.value.toLowerCase() : '';
    tbody.innerHTML = '';

    const filtrados = usuarios.filter(u => 
      u.nombre.toLowerCase().includes(filtro) || 
      u.usuario.toLowerCase().includes(filtro) || 
      u.rol.toLowerCase().includes(filtro)
    );

    if (filtrados.length === 0) {
      tbody.innerHTML = '<tr><td colspan="4" style="text-align:center; padding: 1rem;">No se encontraron usuarios</td></tr>';
      return;
    }

    filtrados.forEach(u => {
      const tr = document.createElement('tr');
      tr.innerHTML = `
        <td style="padding: 0.5rem;">${u.nombre}</td>
        <td style="padding: 0.5rem;">${u.usuario}</td>
        <td style="padding: 0.5rem;">${u.rol}</td>
        <td style="padding: 0.5rem; display: flex; gap: 0.5rem;">
          <button onclick="prepararEdicion('${u.usuario}', '${u.nombre}', '${u.rol}')" style="background: #fbc02d; color: #222; border: none; padding: 0.4rem 0.8rem; border-radius: 4px; cursor: pointer;">Editar</button>
          <button onclick="eliminarUsuario('${u.usuario}')" style="background: #e53935; color: white; border: none; padding: 0.4rem 0.8rem; border-radius: 4px; cursor: pointer;">Eliminar</button>
        </td>
      `;
      tbody.appendChild(tr);
    });
  }

  await cargarUsuarios();

  const busquedaInput = document.getElementById('busqueda');
  if (busquedaInput) {
    busquedaInput.addEventListener('input', renderizarTabla);
  }

  document.getElementById('btn-nuevo').onclick = () => {
    form.reset();
    form.hidden = false;
    modoEdicion = false;
    document.getElementById('form-titulo').textContent = 'Nuevo usuario';
    document.getElementById('form-username').readOnly = false;
    document.getElementById('form-contrasena').required = true;
  };

  document.getElementById('btn-cancelar').onclick = () => {
    form.hidden = true;
  };

  document.getElementById('btn-logout').onclick = async () => {
    await fetch('/api/logout', { method: 'POST', credentials: 'include' });
    window.location.href = '/index.html';
  };

  document.getElementById('btn-guardar').onclick = async (e) => {
    e.preventDefault();
    
    const nombre = document.getElementById('form-nombre').value.trim();
    const usuario = document.getElementById('form-username').value.trim();
    const contrasena = document.getElementById('form-contrasena').value;
    const rol = document.getElementById('form-rol').value;

    if (!nombre || !usuario) {
      mostrarAlerta('Nombre y usuario son obligatorios', 'error');
      return;
    }

    const payload = { nombre, usuario, contrasena, rol };
    const method = modoEdicion ? 'PUT' : 'POST';

    try {
      const res = await fetch('/api/usuarios', {
        method: method,
        headers: { 'Content-Type': 'application/json' },
        credentials: 'include',
        body: JSON.stringify(payload)
      });

      const data = await res.text();

      if (res.ok) {
        alert(modoEdicion ? 'Usuario actualizado correctamente' : 'Usuario creado correctamente');
        window.location.reload();
      } else {
        mostrarAlerta(`Error (${res.status}): ${data}`, 'error');
      }
    } catch (error) {
      mostrarAlerta('Error de red al intentar guardar', 'error');
    }
  };

  window.prepararEdicion = (usuario, nombre, rol) => {
    form.hidden = false;
    modoEdicion = true;
    document.getElementById('form-titulo').textContent = 'Editar usuario';
    document.getElementById('form-nombre').value = nombre;
    document.getElementById('form-username').value = usuario;
    document.getElementById('form-username').readOnly = true;
    document.getElementById('form-contrasena').value = '';
    document.getElementById('form-contrasena').required = false;
    document.getElementById('form-rol').value = rol;
  };
});

async function eliminarUsuario(usuario) {
  if (!confirm(`¿Eliminar al usuario "${usuario}"?`)) return;

  try {
    const res = await fetch('/api/eliminarUsuario', {
      method: 'DELETE',
      headers: { 'Content-Type': 'application/json' },
      credentials: 'include',
      body: JSON.stringify({ usuario })
    });

    if (res.ok) {
      window.location.reload(); 
    } else {
      alert('Error al intentar eliminar el usuario.');
    }
  } catch (err) {
    alert('Error de conexión al eliminar.');
  }
}