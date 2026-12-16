// Render overlapping strips in isolation, using the production vertex shader
// and depth calculation. Solid colours identify which surface won each pixel.
([vertex, shared]) => {
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = 96;
  const gl = canvas.getContext('webgl2', {antialias: true});
  const program = gl.createProgram();
  const fragment = `#version 300 es
    precision highp float;
    ${shared}
    flat in float planeY;
    in vec3 C;
    uniform vec2 rayY;
    out vec4 colour;
    void main(){
      gl_FragDepth=sceneDepth(planeY,rayY);
      colour=vec4(C,1.);
    }`;
  for (const [source, type] of [[vertex, gl.VERTEX_SHADER], [fragment, gl.FRAGMENT_SHADER]]) {
    const shader = gl.createShader(type);
    gl.shaderSource(shader, source);
    gl.compileShader(shader);
    if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw Error(gl.getShaderInfoLog(shader));
    gl.attachShader(program, shader);
  }
  gl.linkProgram(program);
  if (!gl.getProgramParameter(program, gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  const uniform = name => gl.getUniformLocation(program, name);
  gl.enable(gl.DEPTH_TEST);
  gl.depthFunc(gl.LESS);
  gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
  gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 0, 0);
  gl.enableVertexAttribArray(0);
  gl.vertexAttrib3f(1, 0, 1, 0);
  const pixels = new Uint8Array(96 * 96 * 4);
  function plane(y, red, w) {
    gl.vertexAttribI4ui(4, red ? 13 : 2, 0, 0, 0);
    gl.vertexAttrib4f(3, 0, red ? 0 : 1, red ? 1 : 0, 1);
    const points = [-w,y,0, w,y,0, -w,y,-w, w,y,-w];
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(points), gl.STREAM_DRAW);
    gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
  }

  // Camera pitched down toward the road, with small lateral movements.
  const far = 32500, near = .31, a = (far + near) / (near - far), b = 2 * near * far / (near - far);
  const sin = .8, cos = .6;
  for (const mirror of [-1, 1]) {
    for (const height of [25, 280, 900, 1650, 2850]) {
      gl.uniform3f(uniform('eye'), 0, mirror * height, 0);
      gl.uniform2f(uniform('rayY'), mirror * cos / 96, mirror * (-cos * .5 - sin));
      for (let shift = 0; shift < 5; shift++) {
        gl.uniformMatrix4fv(uniform('vp'), false, [
          2, 0, 0, 0,
          0, 2*cos*mirror, sin*a*mirror, -sin*mirror,
          0, -2*sin, cos*a, -cos,
          -shift*.053, -2*cos*height, b-sin*a*height, sin*height
        ]);
        for (const gap of [0, .01, -.01]) {
          gl.clear(gl.DEPTH_BUFFER_BIT | gl.COLOR_BUFFER_BIT);
          plane(1, false, height * 2.3);
          plane(1 + gap, true, height * 2.8);
          gl.readPixels(0, 0, 96, 96, gl.RGBA, gl.UNSIGNED_BYTE, pixels);
          // The green surface draws first and should win exact ties.
          const channel = gap * mirror > 0 ? 0 : 1;
          for (let i = channel; i < pixels.length; i += 4)
            if (pixels[i] !== 255) throw Error(`Depth conflict at height ${height}, gap ${gap}, mirror ${mirror}`);
        }
      }
    }
  }
}
