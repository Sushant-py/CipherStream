import asyncio
import websockets
import ssl

async def test_webrtc():
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
    ctx.check_hostname = False
    ctx.verify_mode = ssl.CERT_NONE
    
    async with websockets.connect('wss://127.0.0.1:8080', ssl=ctx) as ws:
        await ws.send('WebRTC SDP Offer: v=0...')
        print('Sent WebRTC data to C server!')

asyncio.get_event_loop().run_until_complete(test_webrtc())
