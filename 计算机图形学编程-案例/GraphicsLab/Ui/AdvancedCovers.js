.pragma library
.import "CoverShapes.js" as S

// 封面与实验共用图形语言。用不同形状分别提示投影、贴图和控制点。
function ball(ctx, x, y, radius, from, to) {
    const gradient = ctx.createRadialGradient(x-radius*.36, y-radius*.44, 0, x, y, radius)
    gradient.addColorStop(0, "#ffffff")
    gradient.addColorStop(0.28, from)
    gradient.addColorStop(1, to)
    S.disc(ctx, [x, y], radius, gradient)
}

function shadow(ctx) {
    S.polygon(ctx, [[-88,20],[0,-16],[88,20],[0,56]], "#b5c7fa")
    S.shadow(ctx, 21, 26, 43, "rgba(47,41,120,.65)")
    S.polygon(ctx, [[-47,9],[-16,18],[63,28],[35,20]], "#6579bd")
    ball(ctx, -24, -8, 32, "#8a92ff", "#4840af")
    S.disc(ctx, [-68,-46], 9, "#ffae43")
    ctx.setLineDash([2,3])
    S.polygon(ctx, [[-68,-46],[54,24]], null, "#f0a24f", 1.5)
    ctx.setLineDash([])
}

function sky(ctx) {
    // 两侧各画半幅山景，地平线在公共边相接。
    const top = [[-59,-26],[0,-52],[59,-26],[0,0]]
    S.polygon(ctx, top, "#74bbfa")
    for (let side of [-1,1]) {
        ctx.save()
        ctx.scale(side, 1)
        ctx.transform(1,-26/59,0,1,0,0)
        S.polygon(ctx, [[0,0],[59,0],[59,53],[0,53]], side > 0 ? "#9ee2ff" : "#62c7ef")
        if (side === 1) S.disc(ctx, [39,14], 7, "#ffe691")
        S.polygon(ctx, [[0,31],[18,13],[43,34],[59,23],[59,53],[0,53]], "#3484ad")
        S.polygon(ctx, [[0,39],[21,29],[49,46],[59,38],[59,53],[0,53]], side > 0 ? "#177483" : "#229799")
        S.polygon(ctx, [[0,53],[0,0],[59,0]], null, "#eafaff", 1.6)
        ctx.restore()
    }
}

function surface(ctx, detail) {
    // 对同一张参数网格改变位移频率，形成凹凸与细分两种示意。
    const n = detail ? 20 : 9
    function point(i,j) {
        let u=i/n, v=j/n
        let z = detail ? 8*Math.cos(u*25)*Math.cos(v*25)
                       : 29*Math.sin(u*5)*Math.cos(v*4)
        return [(u-v)*77, (u+v-1)*35-z]
    }
    for (let j=0;j<n;j++) {
        for (let i=0;i<n;i++) {
            const a=point(i,j), b=point(i+1,j), c=point(i+1,j+1), d=point(i,j+1)
            if (detail) {
                const t = Math.round((a[1]-b[1]+17)*4)
                S.polygon(ctx,[a,b,c,d], "rgb("+(114+t)+","+(81+t)+",230)", "#8d77db", 0.35)
            } else {
                S.polygon(ctx,[a,b,c,d], (i+j)%2 ? "#5bcaac" : "#88e1c7", "#126868", 0.9)
                S.polygon(ctx,[b,d],null,"#218784",0.75)
            }
        }
    }
}

function curve(ctx) {
    const points=[[-76,32],[-38,-54],[42,54],[76,-35]]
    S.polygon(ctx,points,null,"#b28353",1.6)
    ctx.beginPath()
    ctx.moveTo(-76,32)
    ctx.bezierCurveTo(-38,-54,42,54,76,-35)
    ctx.strokeStyle="#e76b32"
    ctx.lineWidth=4
    ctx.stroke()
    for (let p of points) {
        S.disc(ctx,p,5.4,"#95444e")
        S.disc(ctx,p,3.1,"white")
    }
}

function triangles(ctx) {
    for (const dir of [-1,1]) {
        ctx.save()
        ctx.scale(dir,1)
        S.polygon(ctx,[[8,-2],[54,-37],[58,21]],dir===1 ? "#3187df" : "#50bcf8")
        S.polygon(ctx,[[8,4],[58,27],[9,49]],dir===1 ? "#2756b9" : "#3482e3")
        S.polygon(ctx,[[3,-7],[3,-56],[49,-42]],dir===1 ? "#5cc9f6" : "#83dbfe")
        S.arrow(ctx,[56,-12],[82,-22],"#ff8748")
        ctx.restore()
    }
}

function layers(ctx) {
    for (let i=0;i<3;i++) {
        let y=27-i*27
        S.polygon(ctx,[[-63,y],[0,y-27],[63,y],[0,y+27],[-63,y]],
                  ["#7f5dc6","rgba(216,92,162,.75)","rgba(255,159,62,.81)"][i],"#ffffff",1.5)
    }
}

function water(ctx) {
    S.disc(ctx,[24,-24],21,"#ffb85c")
    for(let i=0;i<5;i++) {
        let y=-7+12*i, x=-74+i*6
        ctx.beginPath()
        ctx.moveTo(x,y)
        for(let j=0;j<3;j++)
            ctx.bezierCurveTo(x+j*46+20,y-26, x+j*46+23,y+23, x+(j+1)*46,y)
        ctx.strokeStyle=["#42cee1","#179eca","#1382c4","#0f67b3","#164581"][i]
        ctx.lineWidth=7
        ctx.stroke()
    }
}

function rays(ctx) {
    S.shadow(ctx,14,43,59,"rgba(30,48,96,.42)")
    ball(ctx,14,1,39,"#76d7ef","#2941ac")
    S.arrow(ctx,[-84,-3],[-18,-22],"#e16835")
    S.arrow(ctx,[-18,-22],[-34,-53],"#ee9b31")
    S.arrow(ctx,[-18,-22],[49,-12],"#ffe8ae")
    S.arrow(ctx,[49,-12],[83,16],"#e16835")
}
