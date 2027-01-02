# The whole codec as its authors wrote it, for turning sound into what the actor hears (actor.py only needs the other way).
import os, sys
sys.path.insert(0, os.environ['IRODORI'] + '/space')
def load():
    import irodori_tts.codec as CO
    return CO.DACVAECodec.load(device='cpu')
